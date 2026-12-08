#include <iostream>
#include <fstream>
#include <iomanip>
#include <ctime>
#include <cstdio>
#include <windows.h>
#include <direct.h> // mkdir en Windows
#include <io.h> // para _isatty y _fileno en Windows
using namespace std;

// const y rutas

const int MAX_DETALLES_ORDEN = 15; // Mínimo 15 líneas de detalle por orden
const int MAX_RESULTADOS     = 20; // Límite de resultados para búsquedas múltiples

const char* RUTA_TALLER    = "datos/taller.bin";
const char* RUTA_VEHICULOS = "datos/vehiculos.bin";
const char* RUTA_MECANICOS = "datos/mecanicos.bin";
const char* RUTA_REPUESTOS = "datos/repuestos.bin";
const char* RUTA_ORDENES   = "datos/ordenes.bin";

const int MAX_TOP_REPUESTOS = 10;
// enum (Códigos de retorno para especificar tipo de error)
enum CodigoResultado {
    RES_OK = 0,
    RES_ERROR_ARCHIVO,
    RES_NO_EXISTE,
    RES_ELIMINADO,
    RES_DUPLICADO,
    RES_DATOS_INVALIDOS,
    RES_TIENE_RELACIONES,
    RES_VEHICULO_NO_EXISTE,
    RES_VEHICULO_ELIMINADO,
    RES_MECANICO_NO_EXISTE,
    RES_MECANICO_DE_BAJA,
    RES_REPUESTO_NO_EXISTE,
    RES_REPUESTO_ELIMINADO,
    RES_ORDEN_YA_ABIERTA,
    RES_LIMITE_ORDENES_MECANICO,
    RES_KM_MENOR,
    RES_ORDEN_NO_ABIERTA,
    RES_ORDEN_YA_ANULADA,
    RES_STOCK_INSUFICIENTE,
    RES_LIMITE_DETALLES,
    RES_DETALLE_VACIO_SIN_MANO_OBRA
};

// structs

struct ArchivoHeader { // Registra de forma independiente en cada .bin (excepto taller)
    int cantidadRegistros; // Total histórico incluyendo borrado lógico
    int proximoID;
    int registrosActivos;  // Total sin borrado lógico (false)
    int version;
};

struct Taller{
    char nombre[100];
    char rif[20];
    char direccion[200];
    char telefono[20];
    time_t fechaCreacion;
    time_t fechaUltimaModificacion;
};

struct Vehiculo{
    int  id;
    char placa[10];
    char marca[50];
    char modelo[50];
    int  anio;
    int  kilometraje;
    char nombrePropietario[100];
    char cedulaPropietario[20];
    char telefonoPropietario[20];

    bool eliminado;
    time_t fechaCreacion;
    time_t fechaUltimaModificacion;
};

struct Mecanico{
    int  id;
    char nombre[100];
    char cedula[20];
    char especialidad[20];
    char fechaIngreso[11];

    bool eliminado;        // true = dado de baja
    time_t fechaCreacion;
    time_t fechaUltimaModificacion;    
};

struct Repuesto {
    int     id;
    char    codigo[20];
    char    nombre[100];
    char    marca[50];
    float   precio;
    int     stock;
    int     stockMinimo;

    bool eliminado;        // true = dado de baja
    time_t fechaCreacion;
    time_t fechaUltimaModificacion; 
};

struct DetalleOrden {
    int     idRepuesto;
    int     cantidad;
    float   precioUnitario;
};

struct OrdenServicio {
    int     id;
    int     idVehiculo;
    int     idMecanico;
    char    fechaApertura[11]; //yyyy-mm-dd
    char    fechaCierre[11]; //vacia mientras la orden esté abierta
    char    estado[12]; // Abierta, Cerrada, anulada
    char    descripcionFalla[200];
    int     kilometrajeIngreso;
    float   manoObra;

    //    
    DetalleOrden detalles [MAX_DETALLES_ORDEN];
    int           numDetalles;

    bool eliminado;        // no se elimina: siempre false
    time_t fechaCreacion;
    time_t fechaUltimaModificacion; 
};

struct TopRepuesto {
    int  id;
    char codigo[20];
    char nombre[100];
    int  unidadesConsumidas;
};

struct ProblemaIntegridad {
    char descripcion[220];
};

struct ResultadoIntegridad {
    int numVehiculos;
    int numMecanicos;
    int numRepuestos;
    int numOrdenes;
    int totalProblemas;
    ProblemaIntegridad problemas[100];
};

//=============================
//      CAPA PERSISTENCIA
//=============================

void crearDirectorio(const char* ruta) {
    _mkdir(ruta);
    // Requiere validación?
}

long calcularOffset(int id, size_t tamanioEstructura) {
    int indiceFisico = id - 1;
    return static_cast<long>(sizeof(ArchivoHeader) + indiceFisico * tamanioEstructura);
}
// Inicializar archivo de entidad con su ArchivoHeader si no existe
bool inicializarArchivoEntidad(const char* ruta) {
    ifstream taller(ruta, ios::binary);
    if (taller.is_open()) {
        // Si existe verificamos que tenga el tamaño de al menos un ArchivoHeader
        taller.seekg(0, ios::end);
        streampos tam = taller.tellg();
        taller.close();
        if (tam >= static_cast<streampos>(sizeof(ArchivoHeader))) {
            return true; // Existe, listo para usar
        }
    }

    ofstream crear(ruta, ios::binary | ios::out);
    if (!crear.is_open()) {
        return false;
    }
    // Valores Iniciales
    ArchivoHeader headerInicial;
    headerInicial.cantidadRegistros = 0;
    headerInicial.proximoID         = 1;
    headerInicial.registrosActivos  = 0;
    headerInicial.version           = 1;
    
    crear.write(reinterpret_cast<const char*>(&headerInicial), sizeof(ArchivoHeader));
    bool exito = crear.good();
    crear.close();
    return exito;
}

bool leerHeader(const char* ruta, ArchivoHeader &header) {
    ifstream archivo(ruta, ios::binary);
    if (!archivo.is_open()) {
        return false;
    }
    archivo.seekg(0, ios::beg);
    archivo.read(reinterpret_cast<char*>(&header), sizeof(ArchivoHeader));
    bool exito = archivo.good();
    archivo.close();
    return exito;
}

bool actualizarHeader(const char* ruta, const ArchivoHeader &header) {
    fstream archivo(ruta, ios::binary | ios::in | ios::out);
    if (!archivo.is_open()) {
        return false;
    }
    archivo.seekp(0, ios::beg);
    archivo.write(reinterpret_cast<const char*>(&header), sizeof(ArchivoHeader));
    bool exito = archivo.good();
    archivo.close();
    return exito;
}

// Auxiliar que retorna el total histórico de registros desde el Header
int persistenciaObtenerTotalRegistros(const char* ruta) {
    ArchivoHeader h;
    if (!leerHeader(ruta, h)) {
        return 0;
    }
    return h.cantidadRegistros;
}

bool existeArchivoTaller() {
    ifstream archivo(RUTA_TALLER, ios::binary);
    if (!archivo.is_open()) return false;
    archivo.seekg(0, ios::end);
    bool valido = (archivo.tellg()) >= static_cast<streampos>(sizeof(Taller));
    archivo.close();
    return valido;
}

bool guardarTaller(Taller &datos) {
    ofstream archivo(RUTA_TALLER, ios::binary | ios::out);
    if (!archivo.is_open()) return false;

    time_t ahora = time(nullptr);
    datos.fechaCreacion           = ahora;
    datos.fechaUltimaModificacion = ahora;

    archivo.write(reinterpret_cast<const char*>(&datos), sizeof(Taller));
    bool exito = archivo.good();
    archivo.close();
    return exito;
}

bool leerTaller(Taller &datos) {
    ifstream archivo(RUTA_TALLER,ios::binary);
    if (!archivo.is_open()) return false;

    archivo.seekg(0, ios::beg);
    archivo.read(reinterpret_cast<char*>(&datos), sizeof(Taller));
    bool exito = archivo.good();
    archivo.close();
    return exito;
}

//============================================
//         CAPA DE PERSISTENCIA: VEHICULOS
//============================================

CodigoResultado persistenciaGuardarVehiculo(Vehiculo &nuevo, int &idAsignado){
    ArchivoHeader h;
    if (!leerHeader(RUTA_VEHICULOS, h)) return RES_ERROR_ARCHIVO;

    time_t ahora = time(nullptr);
    nuevo.id                      = h.proximoID;
    nuevo.eliminado               = false;
    nuevo.fechaCreacion           = ahora;
    nuevo.fechaUltimaModificacion = ahora;

    fstream archivo(RUTA_VEHICULOS, ios::binary | ios::in | ios::out); 
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;
    
    long pos = calcularOffset(nuevo.id, sizeof(Vehiculo));
    archivo.seekp(pos, ios::beg);
    archivo.write(reinterpret_cast<const char*>(&nuevo), sizeof(Vehiculo));
    if (!archivo.good()) {
        archivo.close();
        return RES_ERROR_ARCHIVO;
    }
    archivo.close();

    h.cantidadRegistros++;
    h.registrosActivos++;
    h.proximoID++;
    if (!actualizarHeader(RUTA_VEHICULOS, h)) return RES_ERROR_ARCHIVO;

    idAsignado = nuevo.id;
    return RES_OK;
}

CodigoResultado persistenciaLeerVehiculoPorID(int id, Vehiculo &registro, long* posBytesLeida = nullptr){
    ArchivoHeader h;
    if (!leerHeader(RUTA_VEHICULOS, h)) return RES_ERROR_ARCHIVO;
    if (id < 1 || id > h.cantidadRegistros) return RES_NO_EXISTE;

    ifstream archivo(RUTA_VEHICULOS, ios::binary);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;

    long pos = calcularOffset(id, sizeof(Vehiculo));
    if (posBytesLeida != nullptr) *posBytesLeida = pos;

    archivo.seekg(pos, ios::beg);
    archivo.read(reinterpret_cast<char*>(&registro), sizeof(Vehiculo));
    bool ok = archivo.good();
    archivo.close();

    return ok ? RES_OK : RES_ERROR_ARCHIVO;
}

CodigoResultado persistenciaSobrescribirVehiculo(Vehiculo &registro){
    ArchivoHeader h;
    if (!leerHeader(RUTA_VEHICULOS, h)) return RES_ERROR_ARCHIVO;
    if (registro.id < 1 || registro.id > h.cantidadRegistros) return RES_NO_EXISTE;

    registro.fechaUltimaModificacion = time(nullptr);

    fstream archivo(RUTA_VEHICULOS, ios::binary | ios::in | ios::out);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;

    long pos = calcularOffset(registro.id, sizeof(Vehiculo));
    archivo.seekp(pos, ios::beg);
    archivo.write(reinterpret_cast<const char*>(&registro), sizeof(Vehiculo));
    bool ok= archivo.good();
    archivo.close();

    return ok ? RES_OK : RES_ERROR_ARCHIVO;
}

CodigoResultado persistenciaEliminarVehiculo(int id){
    Vehiculo v;
    CodigoResultado res = persistenciaLeerVehiculoPorID(id, v);
    if (res != RES_OK) return res;
    if (v.eliminado) return RES_ELIMINADO;

    v.eliminado = true;
    res = persistenciaSobrescribirVehiculo(v);
    if (res != RES_OK) return res;

    ArchivoHeader h;
    if (!leerHeader(RUTA_VEHICULOS, h)) return RES_ERROR_ARCHIVO;
    if (h.registrosActivos > 0) h.registrosActivos--;
    if (!actualizarHeader(RUTA_VEHICULOS, h)) return RES_ERROR_ARCHIVO;

    return RES_OK;
}

CodigoResultado persistenciaContarVehiculosActivos(int &cantidad){
    ArchivoHeader h;
    if (!leerHeader(RUTA_VEHICULOS, h)) return RES_ERROR_ARCHIVO;
    cantidad = h.registrosActivos;
    return RES_OK;
}

//==========================================
//       CAPA DE PERSISTENCIA: MECANICOS
//==========================================

CodigoResultado persistenciaGuardarMecanico(Mecanico &nuevo, int &idAsignado) {
    ArchivoHeader h;
    if (!leerHeader(RUTA_MECANICOS, h)) return RES_ERROR_ARCHIVO;
    // Definimos el momento exacto en el que se guardó
    time_t ahora = time(nullptr);
    nuevo.id                      = h.proximoID;
    nuevo.eliminado               = false;
    nuevo.fechaCreacion           = ahora;
    nuevo.fechaUltimaModificacion = ahora;
    
    fstream archivo(RUTA_MECANICOS, ios::binary | ios::in | ios::out); 
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;
    // Calculamos la posición exacta en bytes para guardar
    long pos = calcularOffset(nuevo.id, sizeof(Mecanico));
    archivo.seekp(pos, ios::beg);
    archivo.write(reinterpret_cast<const char*>(&nuevo), sizeof(Mecanico));
    if (!archivo.good()) {
        archivo.close();
        return RES_ERROR_ARCHIVO;
    }
    archivo.close();
    // Aumentamos contadores del header post guardado
    h.cantidadRegistros++;
    h.registrosActivos++;
    h.proximoID++;
    if (!actualizarHeader(RUTA_MECANICOS, h)) return RES_ERROR_ARCHIVO;

    idAsignado = nuevo.id;
    return RES_OK;
}

CodigoResultado persistenciaLeerMecanicoPorID(int id, Mecanico &registro, long*posBytesLeida = nullptr) {
    ArchivoHeader h;
    if (!leerHeader(RUTA_MECANICOS, h)) return RES_ERROR_ARCHIVO;
    // Validamos que el id existe 
    if (id < 1 || id > h.cantidadRegistros) return RES_NO_EXISTE;

    ifstream archivo(RUTA_MECANICOS, ios::binary);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;
    // Calculamos la posición en la que se encuentra el registro a buscar
    long pos = calcularOffset(id, sizeof(Mecanico));
    if (posBytesLeida != nullptr) *posBytesLeida = pos;
    // Leemos solamente los bytes correspondientes a ese registro
    archivo.seekg(pos, ios::beg);
    archivo.read(reinterpret_cast<char*>(&registro), sizeof(Mecanico));
    bool ok = archivo.good();
    archivo.close();

    return ok ? RES_OK : RES_ERROR_ARCHIVO;
}

CodigoResultado persistenciaSobrescribirMecanico(Mecanico &registro) {
    ArchivoHeader h;

    if (!leerHeader(RUTA_MECANICOS, h)) return RES_ERROR_ARCHIVO;
    if (registro.id < 1 || registro.id > h.cantidadRegistros) return RES_NO_EXISTE;
    
    registro.fechaUltimaModificacion = time(nullptr);

    fstream archivo(RUTA_MECANICOS, ios::binary | ios::in | ios::out);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;
    // Calculamos la posición en la que se encuentra el registro a buscar
    long pos = calcularOffset(registro.id, sizeof(Mecanico));
    // Abrimos desde el principio hasta recorrer de forma exacta lo calculado
    archivo.seekp(pos, ios::beg);
    // Sobreescribimos solamente los bytes correspondientes a ese registro
    archivo.write(reinterpret_cast<const char*>(&registro), sizeof(Mecanico));
    bool ok= archivo.good();
    archivo.close();

    return ok ? RES_OK : RES_ERROR_ARCHIVO;
}

CodigoResultado persistenciaEliminarMecanico(int id) {
    Mecanico m;
    CodigoResultado res = persistenciaLeerMecanicoPorID(id, m);
    if (res != RES_OK) return res;
    if (m.eliminado) return RES_ELIMINADO;

    m.eliminado = true;
    res = persistenciaSobrescribirMecanico(m);
    if (res != RES_OK) return res;

    ArchivoHeader h;
    if (!leerHeader(RUTA_MECANICOS, h)) return RES_ERROR_ARCHIVO;
    if (h.registrosActivos > 0) h.registrosActivos--;
    if (!actualizarHeader(RUTA_MECANICOS, h)) return RES_ERROR_ARCHIVO;

    return RES_OK;
}

int persistenciaContarMecanicosActivos() {
    ArchivoHeader h;
    if (!leerHeader(RUTA_MECANICOS, h)) return 0;
    return h.registrosActivos;
}

//============================================
//       CAPA DE PERSISTENCIA: REPUESTOS
//============================================

CodigoResultado persistenciaGuardarRepuesto(Repuesto &nuevo, int &idAsignado){
    ArchivoHeader h;
    if (!leerHeader(RUTA_REPUESTOS, h)) return RES_ERROR_ARCHIVO;

    time_t ahora = time(nullptr);
    nuevo.id                      = h.proximoID;
    nuevo.eliminado               = false;
    nuevo.fechaCreacion           = ahora;
    nuevo.fechaUltimaModificacion = ahora;

    fstream archivo(RUTA_REPUESTOS, ios::binary | ios::in | ios::out);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;

    long pos = calcularOffset(nuevo.id, sizeof(Repuesto));
    archivo.seekp(pos, ios::beg);
    archivo.write(reinterpret_cast<const char*>(&nuevo), sizeof(Repuesto));
    if (!archivo.good()) {
        archivo.close();
        return RES_ERROR_ARCHIVO;
    }
    archivo.close();

    h.cantidadRegistros++;
    h.registrosActivos++;
    h.proximoID++;
    if (!actualizarHeader(RUTA_REPUESTOS, h)) return RES_ERROR_ARCHIVO;

    idAsignado = nuevo.id;
    return RES_OK;
}

CodigoResultado persistenciaLeerRepuestoPorID(int id, Repuesto &registro, long* posBytesLeida = nullptr){
    ArchivoHeader h;
    if (!leerHeader(RUTA_REPUESTOS, h)) return RES_ERROR_ARCHIVO;
    if (id < 1 || id > h.cantidadRegistros) return RES_NO_EXISTE;

    ifstream archivo(RUTA_REPUESTOS, ios::binary);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;

    long pos = calcularOffset(id, sizeof(Repuesto));
    if (posBytesLeida != nullptr) *posBytesLeida = pos;

    archivo.seekg(pos, ios::beg);
    archivo.read(reinterpret_cast<char*>(&registro), sizeof(Repuesto));
    bool ok = archivo.good();
    archivo.close();

    return ok ? RES_OK : RES_ERROR_ARCHIVO;
}

CodigoResultado persistenciaSobrescribirRepuesto(Repuesto &registro){
    ArchivoHeader h;
    if (!leerHeader(RUTA_REPUESTOS, h)) return RES_ERROR_ARCHIVO;
    if (registro.id < 1 || registro.id > h.cantidadRegistros) return RES_NO_EXISTE;

    registro.fechaUltimaModificacion = time(nullptr);

    fstream archivo(RUTA_REPUESTOS, ios::binary | ios::in | ios::out);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;
    
    long pos = calcularOffset(registro.id, sizeof(Repuesto));
    archivo.seekp(pos, ios::beg);
    archivo.write(reinterpret_cast<const char*>(&registro), sizeof(Repuesto));
    bool ok = archivo.good();
    archivo.close();

    return ok ? RES_OK : RES_ERROR_ARCHIVO;
}

CodigoResultado persistenciaEliminarRepuesto(int id){
    Repuesto r;
    CodigoResultado res = persistenciaLeerRepuestoPorID(id, r);
    if (res != RES_OK) return res;
    if (r.eliminado) return RES_ELIMINADO;

    r.eliminado = true;
    res = persistenciaSobrescribirRepuesto(r);
    if (res != RES_OK) return res;

    ArchivoHeader h;
    if (!leerHeader(RUTA_REPUESTOS, h)) return RES_ERROR_ARCHIVO;
    if (h.registrosActivos > 0) h.registrosActivos--;
    if (!actualizarHeader(RUTA_REPUESTOS, h)) return RES_ERROR_ARCHIVO;

    return RES_OK;
}

int persistenciaContarRepuestosActivos(){
    ArchivoHeader h;
    if (!leerHeader(RUTA_REPUESTOS, h)) return 0;
    return h.registrosActivos;
}

// verificar si orden abierta mecanico deberia ir por aca

//=========================================
//       CAPA DE PERSISTENCIA: ORDENES
//=========================================

CodigoResultado persistenciaGuardarOrden(OrdenServicio &nuevo, int &idAsignado){
    ArchivoHeader h;
    if (!leerHeader(RUTA_ORDENES, h)) return RES_ERROR_ARCHIVO;

    time_t ahora = time(nullptr);
    nuevo.id                      = h.proximoID;
    nuevo.eliminado               = false; //las ordenes no se eleminan fisicamente (siempre flase, se anulan o se cierran) 
    nuevo.fechaCreacion           = ahora;
    nuevo.fechaUltimaModificacion = ahora;

    fstream archivo(RUTA_ORDENES, ios::binary | ios::in | ios::out);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;

    long pos = calcularOffset(nuevo.id, sizeof(OrdenServicio));
    archivo.seekp(pos, ios::beg);
    archivo.write(reinterpret_cast<const char*>(&nuevo), sizeof(OrdenServicio));
    if (!archivo.good()) {
        archivo.close();
        return RES_ERROR_ARCHIVO;
    }
    archivo.close();

    h.cantidadRegistros++;
    h.registrosActivos++;
    h.proximoID++;
    if (!actualizarHeader(RUTA_ORDENES, h)) return RES_ERROR_ARCHIVO;

    idAsignado = nuevo.id;
    return RES_OK;
}

CodigoResultado persistenciaLeerOrdenPorID(int id, OrdenServicio &registro, long* posBytesLeida = nullptr){
    ArchivoHeader h;
    if (!leerHeader(RUTA_ORDENES, h)) return RES_ERROR_ARCHIVO;
    if (id < 1 || id > h.cantidadRegistros) return RES_NO_EXISTE;

    ifstream archivo(RUTA_ORDENES, ios::binary);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;

    long pos = calcularOffset(id, sizeof(OrdenServicio));
    if (posBytesLeida != nullptr) *posBytesLeida = pos;

    archivo.seekg(pos, ios::beg);
    archivo.read(reinterpret_cast<char*>(&registro), sizeof(OrdenServicio));
    bool ok = archivo.good();
    archivo.close();

    return ok ? RES_OK : RES_ERROR_ARCHIVO;
}

CodigoResultado persistenciaSobrescribirOrden(OrdenServicio &registro){
    ArchivoHeader h;
    if (!leerHeader(RUTA_ORDENES, h)) return RES_ERROR_ARCHIVO;
    if (registro.id < 1 || registro.id > h.cantidadRegistros) return RES_NO_EXISTE;

    registro.fechaUltimaModificacion = time(nullptr);

    fstream archivo(RUTA_ORDENES, ios::binary | ios::in | ios::out);
    if (!archivo.is_open()) return RES_ERROR_ARCHIVO;
    
    long pos = calcularOffset(registro.id, sizeof(OrdenServicio));
    archivo.seekp(pos, ios::beg);
    archivo.write(reinterpret_cast<const char*>(&registro), sizeof(OrdenServicio));
    bool ok = archivo.good();
    archivo.close();

    return ok ? RES_OK : RES_ERROR_ARCHIVO;
}

CodigoResultado persistenciaContarOrdenesActivas(int &cantidad){
    ArchivoHeader h;
    if (!leerHeader(RUTA_ORDENES, h)) return RES_ERROR_ARCHIVO;
    cantidad = h.registrosActivos;
    return RES_OK;
}

bool inicializarArchivosSistema() {
    crearDirectorio("datos");
    return inicializarArchivoEntidad(RUTA_VEHICULOS) &&
           inicializarArchivoEntidad(RUTA_MECANICOS) &&
           inicializarArchivoEntidad(RUTA_REPUESTOS) &&
           inicializarArchivoEntidad(RUTA_ORDENES);
}

//=========================
//      CAPA LOGICA
//=========================

//mouske herramienta misteriosa que me ayudara mas tarde
void limpiar(){
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

bool esEntradaInteractiva() {
    return _isatty(_fileno(stdin)) != 0;
}

void pausar() {
    if (cin.eof() || cin.fail()) {
        cout << endl;
        return;
    }

    // Si viene redirigido desde un .txt (prueba automática), no consumimos entrada extra
    if (!esEntradaInteractiva()) {
        cout << endl;
        return;
    }

    cout << "\nPresione Enter para continuar...";
    cin.get();
}

char aMinuscula(char c){
    if(c >= 'A' && c <= 'Z')return c + 32;
    return c;
}

void copiarEnMayusculas(char* destino, const char* origen, int maxLen) {
    if (destino == nullptr || maxLen <= 0) return;
    if (origen == nullptr) {
        destino[0] = '\0';
        return;
    }
    int i = 0;
    while (origen[i] != '\0' && i < maxLen - 1) {
        char c = origen[i];
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 32);
        }
        destino[i] = c;
        i++;
    }
    destino[i] = '\0';
}

bool compararCadenasExactas(const char* s1, const char* s2){
    int i = 0;
    while (s1[i] != '\0' && s2[i] != '\0'){
        if (s1[i] != s2[i]) return false;
        i++;
    }
    return s1[i] == '\0' && s2[i] == '\0';
}

bool compararSubcadenaIgnoreCase(const char* nombre, const char* sub){
    for(int i = 0; nombre[i] != '\0'; i++){
        int k = 0;
        while(nombre[i + k] != '\0' && sub[k] != '\0' && aMinuscula(nombre[i + k]) == aMinuscula(sub[k])){
            k++;
        }
        if (sub[k] == '\0') return true;
    }
    return false;
}

void copiarCadenaSegura(char* destino, const char* origen, int maxLen) {
    if (destino == nullptr || maxLen <= 0) {
        return;
    }
    if (origen == nullptr) {
        destino[0] = '\0';
        return;
    }

    int i = 0;
    while (origen[i] != '\0' && i < maxLen - 1) {
        destino[i] = origen[i];
        i++;
    }
    destino[i] = '\0';
}

bool esCancelar(const char* texto){
    const char* palabra = "cancelar";
    int i = 0;
    while (texto[i] != '\0' && palabra[i] != '\0'){
        if (aMinuscula(texto[i]) != palabra[i]) return false;
        i++;
    }
    return texto[i] == '\0' && palabra[i] =='\0';
}

bool validarPlaca(const char* placa){
    int len = 0;
    while (placa[len] != '\0'){
        char c = placa[len];
        bool esLetra = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        bool esDigito = (c >= '0' && c <= '9');
        if (!esLetra && !esDigito) return false;
        len++;
    }
    return (len >= 6 && len <= 7);
}

bool validarCedula(const char* cedula){
    if (cedula[0] == '\0') return false;
    int i = 0;
    if ((cedula[0] == 'V' || cedula[0] == 'v' ||
         cedula[0] == 'E' || cedula[0] == 'e' ||
         cedula[0] == 'J' || cedula[0] == 'j') && cedula[1] == '-'){
        i=2;
    }
    if (cedula[i] =='\0') return false;
    while (cedula[i] != '\0'){
        if (cedula[i] < '0' || cedula [i] > '9') return false;
        i++;
    }
    return true;
}

void obtenerFechaActualISO(char* salida, int maxLen) {
    if (salida == nullptr || maxLen < 11) return;
    time_t t = time(nullptr);
    tm* ahora = localtime(&t);
    if (ahora == nullptr) {
        copiarCadenaSegura(salida, "2026-01-01", maxLen);
        return;
    }
    int anio = ahora->tm_year + 1900;
    int mes  = ahora->tm_mon + 1;
    int dia  = ahora->tm_mday;

    salida[0]  = static_cast<char>((anio / 1000) % 10 + '0');
    salida[1]  = static_cast<char>((anio / 100) % 10 + '0');
    salida[2]  = static_cast<char>((anio / 10) % 10 + '0');
    salida[3]  = static_cast<char>(anio % 10 + '0');
    salida[4]  = '-';
    salida[5]  = static_cast<char>((mes / 10) + '0');
    salida[6]  = static_cast<char>((mes % 10) + '0');
    salida[7]  = '-';
    salida[8]  = static_cast<char>((dia / 10) + '0');
    salida[9]  = static_cast<char>((dia % 10) + '0');
    salida[10] = '\0';
}

bool esBisiesto(int anio){
    return (anio % 4 == 0 && anio % 100 != 0) || (anio % 400 == 0);
}

bool validarFecha(const char* f){
    if (f == nullptr) return false;

    int len = 0;
    while (f[len] != '\0') len++;
    if (len != 10) return false;
    if (f[4] != '-' || f[7] != '-') return false;

    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (f[i] < '0' || f[i] > '9') return false;
    }

    int anio = (f[0] - '0') * 1000 + (f[1] - '0') * 100 + (f[2] - '0') * 10 + (f[3] - '0');
    int mes  = (f[5] - '0') * 10 + (f[6] - '0');
    int dia  = (f[8] - '0') * 10 + (f[9] - '0');

    if (anio < 1950 || anio > 2100) return false;
    if (mes < 1 || mes > 12) return false;

    int diasPorMes[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDias = diasPorMes[mes - 1];
    if (mes == 2 && esBisiesto(anio)) {
        maxDias = 29;
    }

    return (dia >= 1 && dia <= maxDias);
}

bool pedirConfirmacion(const char* mensaje){
    char resp;
    cout << mensaje << " (S/N): ";
    if (!(cin >> resp)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return false;
    }
    cin.ignore(10000, '\n');
    return (resp == 'S' || resp == 's');
}

//==========================================
//       CAPA DE LOGICA: VEHICULOS
//==========================================

// Declaración previa para que lógica la reconozca
CodigoResultado buscarVehiculoPorPlaca(const char* placa, Vehiculo &salida);

CodigoResultado agregarVehiculo(Vehiculo datos, int &idAsignado){
    idAsignado = 0;
    
    if (datos.placa[0] == '\0' || datos.marca[0] == '\0' || datos.modelo[0] == '\0' ||
        datos.nombrePropietario[0] == '\0' || datos.cedulaPropietario[0] == '\0' || 
        datos.telefonoPropietario[0] == '\0') {
        return RES_DATOS_INVALIDOS;
    }

    // Validamos los formatos de placa, cedula y fecha
    if (!validarPlaca(datos.placa) || !validarCedula(datos.cedulaPropietario)){
        return RES_DATOS_INVALIDOS;
    }

    //Validamos anio (1950 - 2027) y kilometraje (>=0)
    if(datos.anio < 1950 || datos.anio > 2027 || datos.kilometraje < 0){
        return RES_DATOS_INVALIDOS;
    }   
    
    char placaNorm[10]{};
    copiarEnMayusculas(placaNorm, datos.placa, 10);
    copiarCadenaSegura(datos.placa, placaNorm, 10);

    //Validar que la placa no este duplicada
    Vehiculo existente;
    if(buscarVehiculoPorPlaca(datos.placa, existente) == RES_OK){
        return RES_DUPLICADO;
    }

    return persistenciaGuardarVehiculo(datos, idAsignado);
}

CodigoResultado buscarVehiculoPorID(int id, Vehiculo &salida, long* posBytesLeida){
    CodigoResultado res = persistenciaLeerVehiculoPorID(id, salida, posBytesLeida);
    if (res != RES_OK) return res; 
    if (salida.eliminado) return RES_ELIMINADO;
    return RES_OK;
}

CodigoResultado buscarVehiculoPorPlaca(const char* placa, Vehiculo &salida){
    if (placa == nullptr || placa[0] == '\0') return RES_DATOS_INVALIDOS;

    char placaBuscadaNorm[10]{};
    copiarEnMayusculas(placaBuscadaNorm, placa, 10);

    int totalVehiculos = persistenciaObtenerTotalRegistros(RUTA_VEHICULOS);
    for (int i = 1; i <= totalVehiculos; i++) {
        Vehiculo v;
        if (persistenciaLeerVehiculoPorID(i, v) == RES_OK){
            char placaRegNorm[10]{};
            copiarEnMayusculas(placaRegNorm, v.placa, 10);
            if (!v.eliminado && compararCadenasExactas(placaRegNorm, placaBuscadaNorm)) {
                salida = v;
                return RES_OK;
            }
        }
    }
    return RES_NO_EXISTE;
}

CodigoResultado buscarVehiculosPorPropietario(const char* subcadena, Vehiculo resultados[], int &cantidad, bool &hayMas){
    cantidad = 0;
    hayMas = false;

    if (subcadena == nullptr || subcadena[0] == '\0') return RES_DATOS_INVALIDOS;

    int totalVehiculos = persistenciaObtenerTotalRegistros(RUTA_VEHICULOS);
    if (totalVehiculos == 0) return RES_NO_EXISTE;

    for (int id = 1; id <= totalVehiculos; id++) {
        Vehiculo v;
        if (persistenciaLeerVehiculoPorID(id, v) == RES_OK) {
            if (!v.eliminado && compararSubcadenaIgnoreCase(v.nombrePropietario, subcadena)) {
                if (cantidad < MAX_RESULTADOS) {
                    resultados[cantidad] = v;
                    cantidad++;
                } else {
                    hayMas = true;
                    break;
                }
            }
        }
    }
    return (cantidad > 0) ? RES_OK : RES_NO_EXISTE;
}

CodigoResultado listarVehiculos(Vehiculo resultados[], int &cantidad, bool &hayMas){
    cantidad = 0;
    hayMas = false;

    int totalVehiculos = persistenciaObtenerTotalRegistros(RUTA_VEHICULOS);
    if (totalVehiculos == 0) return RES_NO_EXISTE;

    for (int id = 1; id <= totalVehiculos; id++) {
        Vehiculo v;
        if (persistenciaLeerVehiculoPorID(id, v) == RES_OK) {
            if (!v.eliminado) {
                if (cantidad < MAX_RESULTADOS) {
                    resultados[cantidad] = v;
                    cantidad++;
                } else {
                    hayMas = true;
                    break;
                }
            }
        }
    }
    return (cantidad > 0) ? RES_OK : RES_NO_EXISTE;
}

CodigoResultado actualizarVehiculo(int id, Vehiculo nuevosDatos) {
    Vehiculo actual;
    CodigoResultado res = persistenciaLeerVehiculoPorID(id, actual);
    if (res != RES_OK) return res;
    if (actual.eliminado) return RES_ELIMINADO;

    if (nuevosDatos.anio < 1950 || nuevosDatos.anio > 2027 ||
        nuevosDatos.kilometraje < 0 || nuevosDatos.kilometraje < actual.kilometraje) {
        return RES_DATOS_INVALIDOS;
    }

    if (nuevosDatos.marca[0] == '\0' || nuevosDatos.modelo[0] == '\0' ||
        nuevosDatos.nombrePropietario[0] == '\0' || !validarCedula(nuevosDatos.cedulaPropietario) ||
        nuevosDatos.telefonoPropietario[0] == '\0') {
        return RES_DATOS_INVALIDOS;
    }

    actual.anio = nuevosDatos.anio;
    actual.kilometraje = nuevosDatos.kilometraje;

    copiarCadenaSegura(actual.marca, nuevosDatos.marca, 50);
    copiarCadenaSegura(actual.modelo, nuevosDatos.modelo, 50);
    copiarCadenaSegura(actual.nombrePropietario, nuevosDatos.nombrePropietario, 100);
    copiarCadenaSegura(actual.cedulaPropietario, nuevosDatos.cedulaPropietario, 20);
    copiarCadenaSegura(actual.telefonoPropietario, nuevosDatos.telefonoPropietario, 20);

    return persistenciaSobrescribirVehiculo(actual);
}

CodigoResultado eliminarVehiculo(int id){
    Vehiculo v;
    CodigoResultado res = persistenciaLeerVehiculoPorID(id, v);
    if (res != RES_OK) return res;
    if (v.eliminado) return RES_ELIMINADO;

    int totalOrdenes = persistenciaObtenerTotalRegistros(RUTA_ORDENES);
    for (int idOrden = 1; idOrden <= totalOrdenes; idOrden++){
        OrdenServicio o;
        if (persistenciaLeerOrdenPorID(idOrden, o) == RES_OK){
            if (!o.eliminado && o.idVehiculo == id){
                return RES_TIENE_RELACIONES;
            }
        }
    }

    return persistenciaEliminarVehiculo(id);
}

//==========================================
//       CAPA DE LOGICA: MECANICOS
//==========================================

int ContarOrdenesAbiertasMecanico(int idMecanico) {
    // Le preguntamos a la persistencia cuántas órdenes históricas hay en total
    int totalOrdenes = persistenciaObtenerTotalRegistros(RUTA_ORDENES);
    int contador = 0;

    // Recorremos por ID (1 a totalOrdenes) cargando una orden a la vez
    for (int id = 1; id <= totalOrdenes; id++) {
        OrdenServicio o;
        if (persistenciaLeerOrdenPorID(id, o) == RES_OK) {
            // Evalúa que pertenezca al mecánico y esté ABIERTA
            if (!o.eliminado && o.idMecanico == idMecanico && compararCadenasExactas(o.estado, "ABIERTA")) {
                contador++;
            }
        }
    }
    return contador;
}
// Auxiliar que verifica que no existen duplicados (busca mecánico activo)
CodigoResultado buscarMecanicoPorCedula(const char* cedula, Mecanico &salida) {
    int totalMecanicos = persistenciaObtenerTotalRegistros(RUTA_MECANICOS);
    for (int id = 1; id <= totalMecanicos; id++) {
        Mecanico m;
        if (persistenciaLeerMecanicoPorID(id, m) == RES_OK) {
            if (!m.eliminado && compararCadenasExactas(m.cedula, cedula)) {
                salida = m;
                return RES_OK;
            }
        }
    }
    return RES_NO_EXISTE;
}
// Distingue si es activo (RES_OK) o dado de baja (RES_ELIMINADO). Entrega con 'salida'.
CodigoResultado ObtenerMecanicoPorID(int id, Mecanico &salida, long* posBytesLeida = nullptr) {   
    CodigoResultado res = persistenciaLeerMecanicoPorID(id, salida, posBytesLeida);
    if (res != RES_OK) return res;
    if (salida.eliminado) return RES_ELIMINADO; // 'salida' ya tiene los datos para órdenes históricas
    return RES_OK;
}

CodigoResultado registrarMecanico(Mecanico datos, int &idAsignado) {
    // Validamos que los campos no estén vacíos y la especialidad sea válida
    if (datos.nombre[0] == '\0' || !validarCedula(datos.cedula) || !validarFecha(datos.fechaIngreso)) {
        return RES_DATOS_INVALIDOS;
    }
    // Validar que la especialidad sea una de las 5 permitidas caracter por caracter
    const char* permitidas[5] = {"MOTOR", "FRENOS", "ELECTRICIDAD", "SUSPENSION", "GENERAL"};
    bool especialidadValida = false;
    for (int k = 0; k < 5; k++){
        if (compararCadenasExactas(datos.especialidad, permitidas[k])) {
            especialidadValida = true;
            break;
        }
    }
    if (!especialidadValida) return RES_DATOS_INVALIDOS;
    // Validar que la cédula no este duplicada
    Mecanico existente;
    if (buscarMecanicoPorCedula(datos.cedula, existente) == RES_OK) {
        return RES_DUPLICADO; 
    }
    return persistenciaGuardarMecanico(datos, idAsignado);
}
// Activos y Dados de Baja
CodigoResultado listarMecanicos(Mecanico resultados[], int &cantidad, bool &hayMas) {
    // Definimos cantidad de mecánicos en 0 y negamos que hayan más
        cantidad = 0;
        hayMas   = false;

    int totalMecanicos = persistenciaObtenerTotalRegistros(RUTA_MECANICOS);
    if (totalMecanicos == 0) return RES_NO_EXISTE;
    // Solicitamos un mecánico a la vez por su ID, mediante la persistencia
    for(int id = 1; id <= totalMecanicos; id++){
        Mecanico m;
        if (persistenciaLeerMecanicoPorID(id, m) == RES_OK) {
            if (cantidad < MAX_RESULTADOS) {
                resultados[cantidad] = m;
                cantidad++;
            } else {
                hayMas = true;
                break; // Límite alcanzado, dejamos de leer y avisamos que hay más
            }  
        }
    }
    return (cantidad > 0) ? RES_OK : RES_NO_EXISTE;
}
// Dar de baja a un mecánico (Borrado lógico si no tiene órdenes abiertas)
CodigoResultado DarDeBajaMecanico(int id) {
    Mecanico m;
    CodigoResultado res = ObtenerMecanicoPorID(id, m);
    if (res != RES_OK) return res; // Retorna RES_NO_EXISTE o RES_ELIMINADO si ya estaba de baja

    // Rechazado si tiene órdenes abiertas
    if (ContarOrdenesAbiertasMecanico(id) > 0) {
        return RES_TIENE_RELACIONES;
    }
    return persistenciaEliminarMecanico(id);
}

//==========================================
//       CAPA DE LOGICA: REPUESTOS
//==========================================

CodigoResultado buscarRepuestoPorID(int id, Repuesto &salida, long* posBytesLeida = nullptr) {
    CodigoResultado res = persistenciaLeerRepuestoPorID(id, salida, posBytesLeida);
    if (res != RES_OK) return res;
    if (salida.eliminado) return RES_ELIMINADO;
    return RES_OK;
}

CodigoResultado buscarRepuestoPorCodigo(const char* codigo, Repuesto &salida) {
    int totalRepuestos = persistenciaObtenerTotalRegistros(RUTA_REPUESTOS);
    // Recorremos en busca del código exacto y verificamos que el repuesto está activo
    for(int id = 1; id <= totalRepuestos; id++){
        Repuesto r;
        if (persistenciaLeerRepuestoPorID(id, r) == RES_OK) {
            if (!r.eliminado && compararCadenasExactas(r.codigo, codigo)) {
                salida = r;
                return RES_OK;
            }
        }
    }
    return RES_NO_EXISTE;
}

CodigoResultado buscarRepuestosPorNombreParcial(const char* subcadena, Repuesto resultados[], int &cantidad, bool &hayMas) {
    // Definimos cantidad de repuestos en 0 y negamos que hayan más
        cantidad = 0;
        hayMas   = false;

    int totalRepuestos = persistenciaObtenerTotalRegistros(RUTA_REPUESTOS);
    if (totalRepuestos == 0) {
        return RES_NO_EXISTE;
    }
    // Solicitamos un repuesto a la vez por su ID, verificamos su estado y buscamos coincidencias
    for (int id = 1; id <= totalRepuestos; id++) {
        Repuesto r;
        if (persistenciaLeerRepuestoPorID(id, r) == RES_OK) {
            if (!r.eliminado && compararSubcadenaIgnoreCase(r.nombre, subcadena)) {
                if (cantidad < MAX_RESULTADOS) {
                    resultados[cantidad] = r;
                    cantidad++;
                } else {
                    hayMas = true;
                    break; // Límite alcanzado, dejamos de leer y avisamos que hay más
                }
            }
        }
    }
    return (cantidad > 0) ? RES_OK : RES_NO_EXISTE;
}

CodigoResultado registrarRepuesto(Repuesto datos, int &idAsignado){
    //Validaciones de negocio (Precio > 0, Stock >= 0, Stock minimo >=0, Código único)
    if (datos.codigo[0] == '\0' || datos.nombre[0] == '\0' || datos.marca[0] == '\0' ||
        datos.precio <= 0.0f || datos.stock < 0 || datos.stockMinimo < 0) {
        return RES_DATOS_INVALIDOS;
    }
    // Verificamos si ya existe en el inventario
    Repuesto existente;
    if (buscarRepuestoPorCodigo(datos.codigo, existente) == RES_OK) return RES_DUPLICADO;

    return persistenciaGuardarRepuesto(datos, idAsignado);
}

CodigoResultado registrarEntradaMercancia(int idRepuesto, int cantidad, int &nuevoStock){
    // Validamos el rango y el id correspondiente a la mercancia
    if (cantidad <= 0) return RES_DATOS_INVALIDOS;
    Repuesto r; 
    CodigoResultado res = buscarRepuestoPorID(idRepuesto, r);
    if (res != RES_OK) return res; // Entrega el error exacto
    // Definimos los nuevos valores de stock y guardamos
    r.stock += cantidad;
    nuevoStock = r.stock;
    return persistenciaSobrescribirRepuesto(r);
}

CodigoResultado listarRepuestosActivos(Repuesto resultados[], int &cantidad, bool &hayMas) {
    cantidad = 0;
    hayMas   = false;

    int totalRepuestos = persistenciaObtenerTotalRegistros(RUTA_REPUESTOS);

    for (int id = 1; id <= totalRepuestos; id++) {
        Repuesto r;
        if (persistenciaLeerRepuestoPorID(id, r) == RES_OK) {
            if (!r.eliminado) {
                if (cantidad < MAX_RESULTADOS) {
                    resultados[cantidad] = r;
                    cantidad++;
                } else {
                    hayMas = true;
                    break;
                }
            }
        }
    }
    return (cantidad > 0) ? RES_OK : RES_NO_EXISTE;
}

CodigoResultado cambiarPrecioRepuesto(int idRepuesto, float nuevoPrecio){
    if (nuevoPrecio <= 0.0f) return RES_DATOS_INVALIDOS;
    Repuesto r;
    CodigoResultado res = buscarRepuestoPorID(idRepuesto, r);
    if (res != RES_OK) return res;

    r.precio = nuevoPrecio; //no afecta ordenes historicas ya cerradas
    return persistenciaSobrescribirRepuesto(r);
}

CodigoResultado eliminarRepuesto(int idRepuesto) {
    Repuesto r;
    CodigoResultado res = buscarRepuestoPorID(idRepuesto, r);
    if (res != RES_OK) return res;
    
    // Verificamos a través de la persistencia si aparece en alguna orden
    int totalOrdenes = persistenciaObtenerTotalRegistros(RUTA_ORDENES);
    for (int idOrden = 1; idOrden <= totalOrdenes; idOrden++) {
        OrdenServicio o;
        if (persistenciaLeerOrdenPorID(idOrden, o) == RES_OK) {
            if (!o.eliminado) {
                for (int j = 0; j < o.numDetalles; j++) {
                    if (o.detalles[j].idRepuesto == idRepuesto) {
                        return RES_TIENE_RELACIONES; // Rechazado: usado en una orden
                    }
                }
            }
        }
    }
    return persistenciaEliminarRepuesto(idRepuesto);
}

//==========================================
//       CAPA DE LOGICA: ORDENES
//==========================================

// Funcion auxiliar que verifica si un vehiculo ya tiene una orden abierta
CodigoResultado buscarOrdenAbiertaVehiculo(int idVehiculo, OrdenServicio &salida, int* idOrdenEncontrada = nullptr){
    if (idOrdenEncontrada != nullptr) {
        *idOrdenEncontrada = 0;
    }

    if (idVehiculo <= 0) {
        return RES_DATOS_INVALIDOS;
    }

    int totalOrdenes = persistenciaObtenerTotalRegistros(RUTA_ORDENES);
    if (totalOrdenes == 0) {
        return RES_NO_EXISTE;
    }

    for (int id = 1; id <= totalOrdenes; id++) {
        OrdenServicio o;
        if (persistenciaLeerOrdenPorID(id, o) == RES_OK) {
            if (!o.eliminado && o.idVehiculo == idVehiculo && compararCadenasExactas(o.estado, "ABIERTA")) {
                salida = o;
                if (idOrdenEncontrada != nullptr) {
                    *idOrdenEncontrada = o.id;
                }
                return RES_OK;
            }
        }
    }

    return RES_NO_EXISTE;
}

CodigoResultado abrirOrden (int idVehiculo, int idMecanico, const char* fechaApertura, const char* descripcionFalla, int kilometrajeIngreso, int &idAsignado){
    idAsignado = 0;

    // Validamos que la fecha y la descripcion de la falla no esten vacias
    if (fechaApertura == nullptr || descripcionFalla == nullptr ||
        !validarFecha(fechaApertura) || descripcionFalla[0] == '\0'){
        return RES_DATOS_INVALIDOS;
    }

    Vehiculo v;
    CodigoResultado resV = persistenciaLeerVehiculoPorID(idVehiculo, v);
    if (resV == RES_NO_EXISTE || resV == RES_ERROR_ARCHIVO) return RES_VEHICULO_NO_EXISTE;
    if (v.eliminado) return RES_VEHICULO_ELIMINADO;

    Mecanico m;
    CodigoResultado resM = persistenciaLeerMecanicoPorID(idMecanico, m);
    if (resM == RES_NO_EXISTE || resM == RES_ERROR_ARCHIVO) return RES_MECANICO_NO_EXISTE;
    if (m.eliminado) return RES_MECANICO_DE_BAJA;

    OrdenServicio ordenAbierta;
    if (buscarOrdenAbiertaVehiculo(idVehiculo, ordenAbierta) == RES_OK){
        return RES_ORDEN_YA_ABIERTA; // El vehículo ya tiene una orden abierta
    }

    if (ContarOrdenesAbiertasMecanico(idMecanico) >= 3) {
        return RES_LIMITE_ORDENES_MECANICO; // El mecánico tiene 3 órdenes abiertas
    }
    if (kilometrajeIngreso < v.kilometraje) {
        return RES_KM_MENOR; // El kilometraje de ingreso es menor al actual del vehículo
    }

    v.kilometraje = kilometrajeIngreso;
    CodigoResultado resActV = persistenciaSobrescribirVehiculo(v);
    if (resActV != RES_OK) return resActV;

    OrdenServicio nueva{};
    nueva.idVehiculo = idVehiculo;
    nueva.idMecanico = idMecanico;
    nueva.kilometrajeIngreso = kilometrajeIngreso;
    nueva.manoObra = 0.0f;
    nueva.numDetalles = 0;
    nueva.eliminado = false;
    nueva.fechaCierre[0] = '\0';

    int i = 0;
    while (fechaApertura[i] != '\0' && i < 10) {
        nueva.fechaApertura[i] = fechaApertura[i];
        i++;
    }
    nueva.fechaApertura[i] = '\0';

    const char* estInicial = "ABIERTA";
    i = 0;
    while (estInicial[i] != '\0' && i < 11) {
        nueva.estado[i] = estInicial[i];
        i++;
    }
    nueva.estado[i] = '\0';

    i = 0;
    while (descripcionFalla[i] != '\0' && i < 199) {
        nueva.descripcionFalla[i] = descripcionFalla[i];
        i++;
    }
    nueva.descripcionFalla[i] = '\0';

    return persistenciaGuardarOrden(nueva, idAsignado);
}

CodigoResultado buscarOrdenPorID(int id, OrdenServicio &salida, long* posBytesLeida = nullptr){
    if(id <= 0){
        return RES_DATOS_INVALIDOS;
    }

    CodigoResultado res = persistenciaLeerOrdenPorID(id, salida, posBytesLeida);
    if (res != RES_OK){
        return res;
    }

    return RES_OK;
}

CodigoResultado agregarRepuestoAOrden(int idOrden, int idRepuesto, int cantidad){
    // La cantidad debe ser mayor a 0
    if (cantidad <= 0){
        return RES_DATOS_INVALIDOS;
    }

    OrdenServicio orden;
    CodigoResultado resO = buscarOrdenPorID(idOrden, orden);
    if (resO != RES_OK){
        return resO;
    }

    if (!compararCadenasExactas(orden.estado, "ABIERTA")){
        return RES_ORDEN_NO_ABIERTA;
    }
    // Verificamos que el repuesto exista y tenga stock suficiente
    Repuesto rep;
    CodigoResultado resR = buscarRepuestoPorID(idRepuesto, rep);
    if (resR == RES_NO_EXISTE || resR == RES_ERROR_ARCHIVO){
        return RES_REPUESTO_NO_EXISTE;
    }
    if (rep.eliminado) {
        return RES_REPUESTO_ELIMINADO;
    }
    if (rep.stock < cantidad) {
        return RES_STOCK_INSUFICIENTE;
    }

    int idxExistente = -1;
    for (int i = 0; i < orden.numDetalles; i++) {
        if (orden.detalles[i].idRepuesto == idRepuesto) {
            idxExistente = i;
            break;
        }
    }

    if (idxExistente == -1 && orden.numDetalles >= MAX_DETALLES_ORDEN) {
        return RES_LIMITE_DETALLES;
    }

    rep.stock -= cantidad;
    CodigoResultado resRep = persistenciaSobrescribirRepuesto(rep);
    if (resRep != RES_OK) {
        return resRep;
    }

    if (idxExistente != -1) {
        orden.detalles[idxExistente].cantidad += cantidad;
    } else {
        orden.detalles[orden.numDetalles].idRepuesto = idRepuesto;
        orden.detalles[orden.numDetalles].cantidad = cantidad;
        orden.detalles[orden.numDetalles].precioUnitario = rep.precio;
        orden.numDetalles++;
    }

    CodigoResultado resOrd = persistenciaSobrescribirOrden(orden);
    if (resOrd != RES_OK) {
        rep.stock += cantidad;
        persistenciaSobrescribirRepuesto(rep);
        return resOrd;
    }
    return RES_OK;
}

CodigoResultado quitarRepuestoDeOrden(int idOrden, int idRepuesto){
    if (idOrden <= 0 || idRepuesto <= 0) {
        return RES_DATOS_INVALIDOS;
    }

    OrdenServicio orden;
    CodigoResultado resO = buscarOrdenPorID(idOrden, orden);
    if (resO != RES_OK) {
        return resO;
    }

    if (!compararCadenasExactas(orden.estado, "ABIERTA")) {
        return RES_ORDEN_NO_ABIERTA;
    }

    int idx = -1;
    for (int i = 0; i < orden.numDetalles; i++) {
        if (orden.detalles[i].idRepuesto == idRepuesto) {
            idx = i;
            break;
        }
    }

    if (idx == -1) {
        return RES_NO_EXISTE;
    }

    Repuesto rep;
    CodigoResultado resR = persistenciaLeerRepuestoPorID(idRepuesto, rep);
    if (resR == RES_OK) {
        rep.stock += orden.detalles[idx].cantidad;
        CodigoResultado resRep = persistenciaSobrescribirRepuesto(rep);
        if (resRep != RES_OK) {
            return resRep;
        }
    } else if (resR == RES_ERROR_ARCHIVO) {
        return resR;
    }

    for (int i = idx; i < orden.numDetalles - 1; i++) {
        orden.detalles[i] = orden.detalles[i + 1];
    }
    orden.numDetalles--;

    return persistenciaSobrescribirOrden(orden);
}

CodigoResultado cerrarOrden(int idOrden, float manoObra, const char* fechaCierre = nullptr){
    if (idOrden <= 0 || manoObra < 0.0f) {
        return RES_DATOS_INVALIDOS;
    }

    char fechaActual[11]{};
    if (fechaCierre != nullptr && fechaCierre[0] != '\0') {
        if (!validarFecha(fechaCierre)) return RES_DATOS_INVALIDOS;
        copiarCadenaSegura(fechaActual, fechaCierre, 11);
    } else {
        obtenerFechaActualISO(fechaActual, 11);
    }

    OrdenServicio orden;
    CodigoResultado resO = buscarOrdenPorID(idOrden, orden);
    if (resO != RES_OK) {
        return resO;
    }

    if (!compararCadenasExactas(orden.estado, "ABIERTA")){
        return RES_ORDEN_NO_ABIERTA;
    }

    if (orden.numDetalles == 0 && manoObra <= 0.0f) {
        return RES_DETALLE_VACIO_SIN_MANO_OBRA;
    }

    orden.manoObra = manoObra;
    copiarCadenaSegura(orden.fechaCierre, fechaActual, 11);
    copiarCadenaSegura(orden.estado, "CERRADA", 12);

    return persistenciaSobrescribirOrden(orden);
}

CodigoResultado anularOrden (int idOrden){
    if (idOrden <= 0) {
        return RES_DATOS_INVALIDOS;
    }

    OrdenServicio orden;
    CodigoResultado resO = buscarOrdenPorID(idOrden, orden);
    if (resO != RES_OK) {
        return resO;
    }

    if (compararCadenasExactas(orden.estado, "ANULADA")) {
        return RES_ORDEN_YA_ANULADA;
    }

    for (int i = 0; i < orden.numDetalles; i++) {
        Repuesto rep;
        CodigoResultado resR = persistenciaLeerRepuestoPorID(orden.detalles[i].idRepuesto, rep);
        if (resR == RES_OK) {
            rep.stock += orden.detalles[i].cantidad;
            CodigoResultado resRep = persistenciaSobrescribirRepuesto(rep);
            if (resRep != RES_OK) {
                return resRep;
            }
        } else if (resR == RES_ERROR_ARCHIVO) {
            return resR;
        }
    }

    const char* estAnulada = "ANULADA";
    int i = 0;
    while (estAnulada[i] != '\0' && i < 11) {
        orden.estado[i] = estAnulada[i];
        i++;
    }
    orden.estado[i] = '\0';

    return persistenciaSobrescribirOrden(orden);
}

float calcularTotalOrden(const OrdenServicio &orden) {
    float sumaRepuestos = 0.0f;

    for (int i = 0; i < orden.numDetalles && i < MAX_DETALLES_ORDEN; i++) {
        if (orden.detalles[i].cantidad > 0 && orden.detalles[i].precioUnitario >= 0.0f) {
            sumaRepuestos += static_cast<float>(orden.detalles[i].cantidad) * orden.detalles[i].precioUnitario;
        }
    }

    float manoObraValida = (orden.manoObra >= 0.0f) ? orden.manoObra : 0.0f;
    return sumaRepuestos + manoObraValida;
}

CodigoResultado listarOrdenesPorEstado(const char* estadoBuscado, OrdenServicio resultados[], int &cantidad, bool &hayMas){
    cantidad = 0;
    hayMas   = false;
    if (estadoBuscado == nullptr || estadoBuscado[0] == '\0'){
        return RES_DATOS_INVALIDOS;
    }

    char estadoNorm[12]{};
    copiarEnMayusculas(estadoNorm, estadoBuscado, 12);

    int totalOrdenes = persistenciaObtenerTotalRegistros(RUTA_ORDENES);
    if (totalOrdenes == 0) {
        return RES_NO_EXISTE;
    }

    for (int id = 1; id <= totalOrdenes; id++) {
        OrdenServicio o;
        if (persistenciaLeerOrdenPorID(id, o) == RES_OK) {
            if (!o.eliminado && compararCadenasExactas(o.estado, estadoNorm)) {
                if (cantidad < MAX_RESULTADOS) {
                    resultados[cantidad] = o;
                    cantidad++;
                } else {
                    hayMas = true;
                    break;
                }
            }
        }
    }

    return (cantidad > 0) ? RES_OK : RES_NO_EXISTE;
}

CodigoResultado listarOrdenesPorVehiculo(int idVehiculo, OrdenServicio resultados[], int &cantidad, bool &hayMas){
    cantidad = 0;
    hayMas   = false;

    if (idVehiculo <= 0) {
        return RES_DATOS_INVALIDOS;
    }

    int totalOrdenes = persistenciaObtenerTotalRegistros(RUTA_ORDENES);
    if (totalOrdenes == 0) {
        return RES_NO_EXISTE;
    }

    for (int id = 1; id <= totalOrdenes; id++) {
        OrdenServicio o;
        if (persistenciaLeerOrdenPorID(id, o) == RES_OK) {
            if (!o.eliminado && o.idVehiculo == idVehiculo) {
                if (cantidad < MAX_RESULTADOS) {
                    resultados[cantidad] = o;
                    cantidad++;
                } else {
                    hayMas = true;
                    break;
                }
            }
        }
    }

    return (cantidad > 0) ? RES_OK : RES_NO_EXISTE;
}

// ============================================================================
//         MÓDULO DE MANTENIMIENTO: INTEGRIDAD Y BACKUP
// ============================================================================

void registrarProblemaIntegridad(ResultadoIntegridad &res, const char* msg) {
    if (res.totalProblemas < 100) {
        copiarCadenaSegura(res.problemas[res.totalProblemas].descripcion, msg, 220);
    }
    res.totalProblemas++;
}

// Auxiliar de persistencia/mantenimiento: cuenta registros físicos reales vs Header
void verificarHeaderArchivo(const char* ruta, const char* nombreArchivo, int &totalRealesOut, ResultadoIntegridad &res) {
    totalRealesOut = 0;
    char buffer[220]{};

    ArchivoHeader h;
    if (!leerHeader(ruta, h)) {
        snprintf(buffer, sizeof(buffer), "ROTO: No se pudo leer el ArchivoHeader de %s", nombreArchivo);
        registrarProblemaIntegridad(res, buffer);
        return;
    }

    ifstream archivo(ruta, ios::binary);
    if (!archivo.is_open()) {
        snprintf(buffer, sizeof(buffer), "ROTO: No se pudo abrir %s para verificacion.", nombreArchivo);
        registrarProblemaIntegridad(res, buffer);
        return;
    }

    archivo.seekg(sizeof(ArchivoHeader), ios::beg);
    int contReales  = 0;
    int contActivos = 0;

    if (compararCadenasExactas(nombreArchivo, "vehiculos.bin")) {
        Vehiculo v;
        while (archivo.read(reinterpret_cast<char*>(&v), sizeof(Vehiculo))) {
            contReales++;
            if (!v.eliminado) contActivos++;
        }
    } else if (compararCadenasExactas(nombreArchivo, "mecanicos.bin")) {
        Mecanico m;
        while (archivo.read(reinterpret_cast<char*>(&m), sizeof(Mecanico))) {
            contReales++;
            if (!m.eliminado) contActivos++;
        }
    } else if (compararCadenasExactas(nombreArchivo, "repuestos.bin")) {
        Repuesto r;
        while (archivo.read(reinterpret_cast<char*>(&r), sizeof(Repuesto))) {
            contReales++;
            if (!r.eliminado) contActivos++;
        }
    } else if (compararCadenasExactas(nombreArchivo, "ordenes.bin")) {
        OrdenServicio o;
        while (archivo.read(reinterpret_cast<char*>(&o), sizeof(OrdenServicio))) {
            contReales++;
            if (!o.eliminado) contActivos++;
        }
    }
    archivo.close();

    totalRealesOut = contReales;

    if (h.cantidadRegistros != contReales) {
        snprintf(buffer, sizeof(buffer), "ROTO: Header de %s indica %d registros; el archivo contiene %d",
                 nombreArchivo, h.cantidadRegistros, contReales);
        registrarProblemaIntegridad(res, buffer);
    }
    if (h.registrosActivos != contActivos) {
        snprintf(buffer, sizeof(buffer), "ROTO: Header de %s indica %d registros activos; se contaron %d",
                 nombreArchivo, h.registrosActivos, contActivos);
        registrarProblemaIntegridad(res, buffer);
    }
}

ResultadoIntegridad ejecutarVerificacionIntegridad() {
    ResultadoIntegridad res{};
    char buffer[220]{};

    verificarHeaderArchivo(RUTA_VEHICULOS, "vehiculos.bin", res.numVehiculos, res);
    verificarHeaderArchivo(RUTA_MECANICOS, "mecanicos.bin", res.numMecanicos, res);
    verificarHeaderArchivo(RUTA_REPUESTOS, "repuestos.bin", res.numRepuestos, res);
    verificarHeaderArchivo(RUTA_ORDENES,   "ordenes.bin",   res.numOrdenes,   res);

    for (int idRep = 1; idRep <= res.numRepuestos; idRep++) {
        Repuesto r;
        if (persistenciaLeerRepuestoPorID(idRep, r) == RES_OK) {
            if (!r.eliminado && r.stock < 0) {
                snprintf(buffer, sizeof(buffer), "ROTO: Repuesto #%d ('%s') tiene stock negativo (%d)",
                         r.id, r.nombre, r.stock);
                registrarProblemaIntegridad(res, buffer);
            }
        }
    }

    for (int idOrd = 1; idOrd <= res.numOrdenes; idOrd++) {
        OrdenServicio o;
        if (persistenciaLeerOrdenPorID(idOrd, o) == RES_OK) {
            bool esAbierta = compararCadenasExactas(o.estado, "ABIERTA");

            Vehiculo v;
            if (persistenciaLeerVehiculoPorID(o.idVehiculo, v) != RES_OK) {
                snprintf(buffer, sizeof(buffer), "ROTO: Orden #%d apunta al vehiculo ID %d (no existe en vehiculos.bin)",
                         o.id, o.idVehiculo);
                registrarProblemaIntegridad(res, buffer);
            } else if (esAbierta && v.eliminado) {
                snprintf(buffer, sizeof(buffer), "ROTO: Orden ABIERTA #%d apunta al vehiculo ID %d ('%s') eliminado",
                         o.id, o.idVehiculo, v.placa);
                registrarProblemaIntegridad(res, buffer);
            }

            Mecanico m;
            if (persistenciaLeerMecanicoPorID(o.idMecanico, m) != RES_OK) {
                snprintf(buffer, sizeof(buffer), "ROTO: Orden #%d apunta al mecanico ID %d (no existe en mecanicos.bin)",
                         o.id, o.idMecanico);
                registrarProblemaIntegridad(res, buffer);
            } else if (esAbierta && m.eliminado) {
                snprintf(buffer, sizeof(buffer), "ROTO: Orden ABIERTA #%d apunta al mecanico ID %d ('%s') de baja",
                         o.id, o.idMecanico, m.nombre);
                registrarProblemaIntegridad(res, buffer);
            }

            for (int j = 0; j < o.numDetalles; j++) {
                int idRep = o.detalles[j].idRepuesto;
                Repuesto rep;
                if (persistenciaLeerRepuestoPorID(idRep, rep) != RES_OK) {
                    snprintf(buffer, sizeof(buffer), "ROTO: Orden #%d (linea %d) apunta al repuesto ID %d (no existe)",
                             o.id, j + 1, idRep);
                    registrarProblemaIntegridad(res, buffer);
                }
            }
        }
    }

    return res;
}

// Auxiliar para copiar cualquier archivo binario byte a byte
bool copiarArchivoByteAByte(const char* rutaOrigen, const char* rutaDestino) {
    ifstream origen(rutaOrigen, ios::binary);
    if (!origen.is_open()) return false;

    ofstream destino(rutaDestino, ios::binary | ios::out);
    if (!destino.is_open()) {
        origen.close();
        return false;
    }

    char byteBuffer;
    while (origen.read(&byteBuffer, sizeof(char))) {
        destino.write(&byteBuffer, sizeof(char));
    }

    bool ok = destino.good() || origen.eof();
    origen.close();
    destino.close();
    return ok;
}

// Auxiliar para armar "carpeta/archivo.bin" sin usar std::string
void concatenarRuta(char* destino, const char* carpeta, const char* archivo) {
    int i = 0;
    while (carpeta[i] != '\0') { destino[i] = carpeta[i]; i++; }
    destino[i++] = '/';
    int j = 0;
    while (archivo[j] != '\0') { destino[i++] = archivo[j++]; }
    destino[i] = '\0';
}

//Respaldo (Backup) con fecha y hora actual: backup_YYYY-MM-DD_HH-MM
void crearBackup() {
    time_t t = time(nullptr);
    tm* ahora = localtime(&t);

    int anio = ahora->tm_year + 1900;
    int mes  = ahora->tm_mon + 1;
    int dia  = ahora->tm_mday;
    int hora = ahora->tm_hour;
    int min  = ahora->tm_min;

    char carpeta[40] = "backup_";
    carpeta[7]  = (anio / 1000) % 10 + '0';
    carpeta[8]  = (anio / 100) % 10 + '0';
    carpeta[9]  = (anio / 10) % 10 + '0';
    carpeta[10] = (anio % 10) + '0';
    carpeta[11] = '-';
    carpeta[12] = (mes / 10) + '0';
    carpeta[13] = (mes % 10) + '0';
    carpeta[14] = '-';
    carpeta[15] = (dia / 10) + '0';
    carpeta[16] = (dia % 10) + '0';
    carpeta[17] = '_';
    carpeta[18] = (hora / 10) + '0';
    carpeta[19] = (hora % 10) + '0';
    carpeta[20] = '-';
    carpeta[21] = (min / 10) + '0';
    carpeta[22] = (min % 10) + '0';
    carpeta[23] = '\0';

    crearDirectorio(carpeta);

    char rutaDest[100];
    int copiados = 0;

    if (existeArchivoTaller()) {
        concatenarRuta(rutaDest, carpeta, "taller.bin");
        if (copiarArchivoByteAByte(RUTA_TALLER, rutaDest)) copiados++;
    }
    concatenarRuta(rutaDest, carpeta, "vehiculos.bin");
    if (copiarArchivoByteAByte(RUTA_VEHICULOS, rutaDest)) copiados++;

    concatenarRuta(rutaDest, carpeta, "mecanicos.bin");
    if (copiarArchivoByteAByte(RUTA_MECANICOS, rutaDest)) copiados++;

    concatenarRuta(rutaDest, carpeta, "repuestos.bin");
    if (copiarArchivoByteAByte(RUTA_REPUESTOS, rutaDest)) copiados++;

    concatenarRuta(rutaDest, carpeta, "ordenes.bin");
    if (copiarArchivoByteAByte(RUTA_ORDENES, rutaDest)) copiados++;

    cout << "\n✓ Respaldo creado exitosamente (" << copiados << " archivos .bin copiados)." << endl;
    cout << "Ruta del respaldo: " << carpeta << "/" << endl;
}

// ============================================================================
//         MÓDULO DE REPORTES DESDE DISCO
// ============================================================================

// Reporte 1: Historial de un vehículo por placa + total facturado en CERRADAS
void reporteHistorialVehiculo(const char* placaBuscada) {
    Vehiculo v;
    if (buscarVehiculoPorPlaca(placaBuscada, v) != RES_OK) {
        cout << "\nERROR: No se encontró ningún vehículo activo con la placa '" << placaBuscada << "'." << endl;
        return;
    }

    cout << "\n╔════════════════════════════════════════════════════════════════════════╗" << endl;
    cout << "║                     REPORTE 1: HISTORIAL DE VEHÍCULO                   ║" << endl;
    cout << "╠════════════════════════════════════════════════════════════════════════╣" << endl;
    cout << "║ Vehículo    : #" << left << setw(4) << v.id
         << " - " << setw(8) << v.placa
         << "(" << v.marca << " " << v.modelo << " " << v.anio << ")" << endl;
    cout << "║ Kilometraje : " << v.kilometraje << " km" << endl;
    cout << "║ Propietario : " << v.nombrePropietario << " (CI: " << v.cedulaPropietario << ")" << endl;
    cout << "╠════════╦════════════╦══════════════════════╦══════════╦══════════════╣" << endl;
    cout << "║ Orden  ║ Fecha      ║ Mecánico             ║ Estado   ║ Total        ║" << endl;
    cout << "╠════════╬════════════╬══════════════════════╬══════════╬══════════════╣" << endl;

    int totalOrdenes = persistenciaObtenerTotalRegistros(RUTA_ORDENES);
    float totalFacturadoCerradas = 0.0f;
    int contOrdenes = 0;

    for (int idOrd = 1; idOrd <= totalOrdenes; idOrd++) {
        OrdenServicio o;
        if (persistenciaLeerOrdenPorID(idOrd, o) == RES_OK) {
            if (!o.eliminado && o.idVehiculo == v.id) {
                contOrdenes++;

                // Leemos el mecánico desde disco (incluso si está dado de baja)
                Mecanico m;
                const char* nombreMec = "Desconocido";
                if (persistenciaLeerMecanicoPorID(o.idMecanico, m) == RES_OK) {
                    nombreMec = m.nombre;
                }

                float totalOrden = calcularTotalOrden(o);
                if (compararCadenasExactas(o.estado, "CERRADA")) {
                    totalFacturadoCerradas += totalOrden;
                }

                cout << "║ #" << left << setw(5) << o.id
                     << " ║ " << setw(10) << o.fechaApertura
                     << " ║ " << setw(20) << nombreMec
                     << " ║ " << setw(8) << o.estado
                     << " ║ $" << right << setw(11) << fixed << setprecision(2) << totalOrden
                     << " ║" << left << defaultfloat << endl;
            }
        }
    }

    if (contOrdenes == 0) {
        cout << "║          Este vehículo no registra órdenes de servicio.                ║" << endl;
    }
    cout << "╠════════╩════════════╩══════════════════════╩══════════╬══════════════╣" << endl;
    cout << "║ " << left << setw(55) << "TOTAL FACTURADO (Solo órdenes CERRADAS)"
         << " ║ $" << right << setw(11) << fixed << setprecision(2) << totalFacturadoCerradas
         << " ║" << left << defaultfloat << endl;
    cout << "╚═════════════════════════════════════════════════════════╩══════════════╝" << endl;
}

// Reporte 2: Los 10 repuestos más utilizados en órdenes CERRADAS
void reporteRepuestosMasUtilizados() {
    TopRepuesto top[MAX_TOP_REPUESTOS];
    int cantidadEnTop = 0;

    int totalRepuestos = persistenciaObtenerTotalRegistros(RUTA_REPUESTOS);
    int totalOrdenes   = persistenciaObtenerTotalRegistros(RUTA_ORDENES);

    for (int idRep = 1; idRep <= totalRepuestos; idRep++) {
        Repuesto r;
        if (persistenciaLeerRepuestoPorID(idRep, r) != RES_OK || r.eliminado) {
            continue;
        }

        // Contamos cuántas unidades de este repuesto se usaron en órdenes CERRADAS
        int unidades = 0;
        for (int idOrd = 1; idOrd <= totalOrdenes; idOrd++) {
            OrdenServicio o;
            if (persistenciaLeerOrdenPorID(idOrd, o) == RES_OK) {
                if (!o.eliminado && compararCadenasExactas(o.estado, "CERRADA")) {
                    for (int j = 0; j < o.numDetalles; j++) {
                        if (o.detalles[j].idRepuesto == r.id) {
                            unidades += o.detalles[j].cantidad;
                        }
                    }
                }
            }
        }

        // Si tuvo consumo, lo insertamos ordenadamente en el Top 10
        if (unidades > 0) {
            TopRepuesto candidato;
            candidato.id = r.id;
            int i = 0;
            while (r.codigo[i] != '\0' && i < 19) { candidato.codigo[i] = r.codigo[i]; i++; }
            candidato.codigo[i] = '\0';
            i = 0;
            while (r.nombre[i] != '\0' && i < 99) { candidato.nombre[i] = r.nombre[i]; i++; }
            candidato.nombre[i] = '\0';
            candidato.unidadesConsumidas = unidades;

            int posInsertar = -1;
            for (int k = 0; k < cantidadEnTop; k++) {
                if (candidato.unidadesConsumidas > top[k].unidadesConsumidas) {
                    posInsertar = k;
                    break;
                }
            }

            if (posInsertar != -1) {
                int limite = (cantidadEnTop < MAX_TOP_REPUESTOS) ? cantidadEnTop : (MAX_TOP_REPUESTOS - 1);
                for (int k = limite; k > posInsertar; k--) {
                    top[k] = top[k - 1];
                }
                top[posInsertar] = candidato;
                if (cantidadEnTop < MAX_TOP_REPUESTOS) cantidadEnTop++;
            } else if (cantidadEnTop < MAX_TOP_REPUESTOS) {
                top[cantidadEnTop] = candidato;
                cantidadEnTop++;
            }
        }
    }

    cout << "\n╔══════╦══════════════╦══════════════════════════════════╦══════════╗" << endl;
    cout << "║ Pos  ║ Código       ║ Repuesto                         ║ Unidades ║" << endl;
    cout << "╠══════╬══════════════╬══════════════════════════════════╬══════════╣" << endl;
    if (cantidadEnTop == 0) {
        cout << "║      No hay repuestos consumidos en órdenes CERRADAS aún.         ║" << endl;
    } else {
        for (int i = 0; i < cantidadEnTop; i++) {
            cout << "║ #" << left << setw(3) << (i + 1)
                 << " ║ " << setw(12) << top[i].codigo
                 << " ║ " << setw(32) << top[i].nombre
                 << " ║ " << right << setw(8) << top[i].unidadesConsumidas
                 << " ║" << left << endl;
        }
    }
    cout << "╚══════╩══════════════╩══════════════════════════════════╩══════════╝" << endl;
}

// Reporte 3: Facturación por mecánico (activos y dados de baja) en órdenes CERRADAS
void reporteFacturacionPorMecanico() {
    int totalMecanicos = persistenciaObtenerTotalRegistros(RUTA_MECANICOS);
    int totalOrdenes   = persistenciaObtenerTotalRegistros(RUTA_ORDENES);

    cout << "\n╔══════════════════════╦═══════════╦═══════════╦═══════════╗" << endl;
    cout << "║ Mecánico             ║ Órdenes   ║ M. obra   ║ Repuestos ║" << endl;
    cout << "╠══════════════════════╬═══════════╬═══════════╬═══════════╣" << endl;

    if (totalMecanicos == 0) {
        cout << "║        No hay mecánicos registrados en el sistema.       ║" << endl;
    }
    for (int idMec = 1; idMec <= totalMecanicos; idMec++) {
        Mecanico m;
        if (persistenciaLeerMecanicoPorID(idMec, m) != RES_OK) continue;

        int ordenesCerradas  = 0;
        float totalManoObra  = 0.0f;
        float totalRepuestos = 0.0f;

        for (int idOrd = 1; idOrd <= totalOrdenes; idOrd++) {
            OrdenServicio o;
            if (persistenciaLeerOrdenPorID(idOrd, o) == RES_OK) {
                if (!o.eliminado && o.idMecanico == m.id && compararCadenasExactas(o.estado, "CERRADA")) {
                    ordenesCerradas++;
                    totalManoObra += o.manoObra;
                    for (int j = 0; j < o.numDetalles; j++) {
                        totalRepuestos += (o.detalles[j].cantidad * o.detalles[j].precioUnitario);
                    }
                }
            }
        }

        char etiquetaMec[115];
        copiarCadenaSegura(etiquetaMec, m.nombre, 100);
        if (m.eliminado) {
            int len = 0;
            while (etiquetaMec[len] != '\0') len++;
            const char* suf = " (BAJA)";
            int k = 0;
            while (suf[k] != '\0' && len < 114) {
                etiquetaMec[len++] = suf[k++];
            }
            etiquetaMec[len] = '\0';
        }

        cout << "║ " << left << setw(20) << etiquetaMec
             << " ║ " << setw(9) << ordenesCerradas
             << " ║ $" << setw(8) << fixed << setprecision(2) << totalManoObra
             << " ║ $" << setw(8) << fixed << setprecision(2) << totalRepuestos
             << " ║" << defaultfloat << endl;
    }
    cout << "╚══════════════════════╩═══════════╩═══════════╩═══════════╝" << endl;
}

//=========================
//      CAPA VISUAL
//=========================

void menuPrincipal (){
    cout << "╔═══════════════════════════════════════════╗" << endl;
    cout << "║    SISTEMA DE GESTIÓN DE TALLER           ║" << endl;
    cout << "║    Taller: Autoservicio El Wikiti         ║" << endl;
    cout << "╠═══════════════════════════════════════════╣" << endl;
    cout << "║ 1. Gestión de Vehículos                   ║" << endl;
    cout << "║ 2. Gestión de Mecánicos                   ║" << endl;
    cout << "║ 3. Inventario de Repuestos                ║" << endl;
    cout << "║ 4. Órdenes de Servicio                    ║" << endl;
    cout << "║ 5. Reportes                               ║" << endl;
    cout << "║ 6. Mantenimiento                          ║" << endl;
    cout << "║ 0. Salir                                  ║" << endl;
    cout << "╚═══════════════════════════════════════════╝" << endl;
    cout << "Seleccione una opcion: ";
}

//Vehiculos UI
void menuVehículos (){
    cout << "╔═══════════════════════════════════════════╗" << endl;
    cout << "║            GESTIÓN DE VEHÍCULOS           ║" << endl;
    cout << "╠═══════════════════════════════════════════╣" << endl;
    cout << "║ 1. Registrar vehículo                     ║" << endl;
    cout << "║ 2. Buscar vehículo                        ║" << endl;
    cout << "║ 3. Actualizar vehículo                    ║" << endl;
    cout << "║ 4. Eliminar vehículo                      ║" << endl;
    cout << "║ 5. Listar vehículos                       ║" << endl;
    cout << "║ 6. Mostrar vehículos                      ║" << endl;
    cout << "║ 7. Mostrar lista de vehículos             ║" << endl;
    cout << "║ 0. Volver al menú principal               ║" << endl;
    cout << "╚═══════════════════════════════════════════╝" << endl;
    cout << "Seleccione una opcion: ";
}

void mostrarMensajeResultadoVehiculo(CodigoResultado res, const char* msgExito){
    switch (res) {
        case RES_OK:
            cout << "\n[OK] " << msgExito << endl;
            break;
        case RES_DATOS_INVALIDOS:
            cout << "\n[ERROR] Datos invalidos. Verifique placa (6-7 alfanumericos), cedula, anio (1950-2027), kilometraje (>= 0) y campos obligatorios." << endl;
            break;
        case RES_DUPLICADO:
            cout << "\n[ERROR] Ya existe un vehiculo activo con esa placa." << endl;
            break;
        case RES_NO_EXISTE:
            cout << "\n[AVISO] No se encontro el vehiculo solicitado." << endl;
            break;
        case RES_ELIMINADO:
            cout << "\n[AVISO] El vehiculo consultado fue dado de baja." << endl;
            break;
        case RES_TIENE_RELACIONES:
            cout << "\n[ERROR] No se puede eliminar el vehiculo porque tiene ordenes de servicio asociadas." << endl;
            break;
        case RES_ERROR_ARCHIVO:
            cout << "\n[ERROR] Error de lectura/escritura en el archivo de vehiculos." << endl;
            break;
        default:
            cout << "\n[ERROR] Operacion no completada (codigo: " << res << ")." << endl;
            break;
    }
}

void mostrarVehiculo(const Vehiculo &v){
    cout << "----------------------------------------" << endl;
    cout << " ID          : " << v.id << endl;
    cout << " Placa       : " << v.placa << endl;
    cout << " Marca/Modelo: " << v.marca << " " << v.modelo << " (" << v.anio << ")" << endl;
    cout << " Kilometraje : " << v.kilometraje << " km" << endl;
    cout << " Propietario : " << v.nombrePropietario << " (CI: " << v.cedulaPropietario << ")" << endl;
    cout << " Telefono    : " << v.telefonoPropietario << endl;    cout << "----------------------------------------" << endl;
}

void mostrarListaVehiculos(const Vehiculo resultados[], int cantidad, bool hayMas){
    if (cantidad <= 0) {
        cout << "\n[!] No hay vehiculos para mostrar." << endl;
        return;
    }

    cout << "\n=== LISTADO DE VEHICULOS (" << cantidad << ") ===" << endl;
    for (int i = 0; i < cantidad; i++) {
        mostrarVehiculo(resultados[i]);
    }
    if (hayMas) {
        cout << "[AVISO] Se muestran los primeros " << MAX_RESULTADOS << " registros; existen mas en el archivo." << endl;
    }
}

void mostrarVehiculoIndividual(){
    limpiar();
    cout << "=== MOSTRAR VEHICULO ===" << endl;
    int id = 0;
    cout << "Ingrese el ID del vehiculo: ";
    if (!(cin >> id)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return;
    }
    cin.ignore(10000, '\n');

    Vehiculo v{};
    CodigoResultado res = buscarVehiculoPorID(id, v, nullptr);
    if (res == RES_OK) {
        mostrarVehiculo(v);
    } else {
        mostrarMensajeResultadoVehiculo(res, "");
    }
}

void mostrarListaVehiculosCompleta(){
    limpiar();
    cout << "=== LISTA DE VEHICULOS ===" << endl;

    Vehiculo resultados[MAX_RESULTADOS];
    int cantidad = 0;
    bool hayMas = false;

    CodigoResultado res = listarVehiculos(resultados, cantidad, hayMas);

    if (res == RES_OK && cantidad > 0) {
        for (int i = 0; i < cantidad; i++) {
            const Vehiculo &v = resultados[i];
            cout << "----------------------------------------" << endl;
            cout << "ID          : " << v.id << endl;
            cout << "Placa       : " << v.placa << endl;
            cout << "Vehiculo    : " << v.marca << " " << v.modelo << " (" << v.anio << ")" << endl;
            cout << "Kilometraje : " << v.kilometraje << " km" << endl;
            cout << "Propietario : " << v.nombrePropietario << " (C.I: " << v.cedulaPropietario << ")" << endl;
            cout << "Telefono    : " << v.telefonoPropietario << endl;
        }
        cout << "----------------------------------------" << endl;
        cout << "Total de vehiculos mostrados: " << cantidad << endl;
        if (hayMas) {
            cout << "[AVISO] Existen mas vehiculos registrados (limite de " << MAX_RESULTADOS << " por consulta)." << endl;
        }
    } else {
        mostrarMensajeResultadoVehiculo(res, "");
    }
}

void uiRegistrarVehiculo(){
    limpiar();
    cout << "=== REGISTRAR NUEVO VEHICULO ===" << endl;
    cout << "(Escriba CANCELAR en cualquier campo para abortar)" << endl;

    Vehiculo nuevo{};
    cin.ignore(10000, '\n');

    cout << "Placa: ";
    cin.getline(nuevo.placa, 10);
    if (esCancelar(nuevo.placa)) {
        cout << "\nRegistro cancelado por el usuario." << endl;
        return;
    }

    cout << "Marca: ";
    cin.getline(nuevo.marca, 50);
    if (esCancelar(nuevo.marca)) {
        cout << "\nRegistro cancelado por el usuario." << endl;
        return;
    }

    cout << "Modelo: ";
    cin.getline(nuevo.modelo, 50);
    if (esCancelar(nuevo.modelo)) {
        cout << "\nRegistro cancelado por el usuario." << endl;
        return;
    }

    cout << "Anio (1950-2027): ";
    if (!(cin >> nuevo.anio)) {
        cin.clear();
        cin.ignore(10000, '\n');
        nuevo.anio = 0;
    } else {
        cin.ignore(10000, '\n');
    }

    cout << "Kilometraje (>= 0): ";
    if (!(cin >> nuevo.kilometraje)) {
        cin.clear();
        cin.ignore(10000, '\n');
        nuevo.kilometraje = -1;
    } else {
        cin.ignore(10000, '\n');
    }

    cout << "Nombre del Propietario: ";
    cin.getline(nuevo.nombrePropietario, 100);
    if (esCancelar(nuevo.nombrePropietario)) {
        cout << "\nRegistro cancelado por el usuario." << endl;
        return;
    }

    cout << "Cedula del Propietario: ";
    cin.getline(nuevo.cedulaPropietario, 20);
    if (esCancelar(nuevo.cedulaPropietario)) {
        cout << "\nRegistro cancelado por el usuario." << endl;
        return;
    }

    cout << "Telefono del Propietario: ";
    cin.getline(nuevo.telefonoPropietario, 20);
    if (esCancelar(nuevo.telefonoPropietario)) {
        cout << "\nRegistro cancelado por el usuario." << endl;
        return;
    }

    if (!pedirConfirmacion("\nConfirmar registro del vehiculo?")) {
        cin.ignore(10000, '\n');
        cout << "\nRegistro cancelado." << endl;
        return;
    }
    cin.ignore(10000, '\n');

    int idAsignado = 0;
    CodigoResultado res = agregarVehiculo(nuevo, idAsignado);
    mostrarMensajeResultadoVehiculo(res, "Vehiculo registrado exitosamente.");
    if (res == RES_OK) {
        cout << "ID asignado: #" << idAsignado << endl;
    }
}
    
void uiBuscarVehiculo(){
    limpiar();
    cout << "=== BUSCAR VEHICULO ===" << endl;
    cout << "1. Buscar por ID" << endl;
    cout << "2. Buscar por Placa" << endl;
    cout << "3. Buscar por Propietario" << endl;
    cout << "Seleccione una opcion: ";

    int op = 0;
    if (!(cin >> op)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return;
    }

    if (op == 1) {
        int id = 0;
        cout << "Ingrese el ID del vehiculo: ";
        if (!(cin >> id)) {
            cin.clear();
            cin.ignore(10000, '\n');
            return;
        }
        cin.ignore(10000, '\n');

        Vehiculo v{};
        long posBytes = 0;
        CodigoResultado res = buscarVehiculoPorID(id, v, &posBytes);
        if (res == RES_OK) {
            cout << "\n[DEBUG ACCESO ALEATORIO] Registro leido en la posicion: " << posBytes << " bytes." << endl;
            mostrarVehiculo(v);
        } else {
            if (res == RES_ELIMINADO) {
                cout << "\n[DEBUG ACCESO ALEATORIO] Registro ubicado en la posicion: " << posBytes << " bytes." << endl;
            }
            mostrarMensajeResultadoVehiculo(res, "");
        }
    } else if (op == 2) {
        char placa[10]{};
        cout << "Ingrese la placa: ";
        cin >> setw(10) >> placa;
        cin.ignore(10000, '\n');

        Vehiculo v{};
        CodigoResultado res = buscarVehiculoPorPlaca(placa, v);
        if (res == RES_OK) {
            mostrarVehiculo(v);
        } else {
            mostrarMensajeResultadoVehiculo(res, "");
        }
    } else if (op == 3) {
        char subcadena[100];
        cin.ignore(10000, '\n');
        cout << "Ingrese parte del nombre del propietario: ";
        cin.getline(subcadena, 100);

        Vehiculo resultados[MAX_RESULTADOS];
        int cantidad = 0;
        bool hayMas = false;
        CodigoResultado res = buscarVehiculosPorPropietario(subcadena, resultados, cantidad, hayMas);
        if (res == RES_OK) {
            mostrarListaVehiculos(resultados, cantidad, hayMas);
        } else {
            mostrarMensajeResultadoVehiculo(res, "");
        }
    } else {
        cin.ignore(10000, '\n');
        cout << "\nOpcion invalida." << endl;
    }
}

void uiActualizarVehiculo(){
    limpiar();
    cout << "=== ACTUALIZAR VEHICULO ===" << endl;
    int id = 0;
    cout << "Ingrese el ID del vehiculo: ";
    if (!(cin >> id)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return;
    }

    Vehiculo actual{};
    CodigoResultado resBusq = buscarVehiculoPorID(id, actual, nullptr);
    if (resBusq != RES_OK) {
        cin.ignore(10000, '\n');
        mostrarMensajeResultadoVehiculo(resBusq, "");
        return;
    }

    cout << "\nVehiculo actual:" << endl;
    mostrarVehiculo(actual);

    Vehiculo nuevosDatos{};
    cin.ignore(10000, '\n');
    cout << "Nueva Marca: ";
    cin.getline(nuevosDatos.marca, 50);

    cout << "Nuevo Modelo: ";
    cin.getline(nuevosDatos.modelo, 50);

    cout << "Nuevo Anio (1950-2027): ";
    if (!(cin >> nuevosDatos.anio)) {
        cin.clear();
        cin.ignore(10000, '\n');
        nuevosDatos.anio = 0;
    } else {
        cin.ignore(10000, '\n');
    }

    cout << "Nuevo Kilometraje (>= " << actual.kilometraje << "): ";
    if (!(cin >> nuevosDatos.kilometraje)) {
        cin.clear();
        cin.ignore(10000, '\n');
        nuevosDatos.kilometraje = -1;
    } else {
        cin.ignore(10000, '\n');
    }

    cout << "Nuevo Nombre del Propietario: ";
    cin.getline(nuevosDatos.nombrePropietario, 100);

    cout << "Nueva Cedula del Propietario: ";
    cin.getline(nuevosDatos.cedulaPropietario, 20);

    cout << "Nuevo Telefono del Propietario: ";
    cin.getline(nuevosDatos.telefonoPropietario, 20);

    if (!pedirConfirmacion("\nConfirmar actualizacion del vehiculo?")) {
        cin.ignore(10000, '\n');
        cout << "\nActualizacion cancelada." << endl;
        return;
    }
    cin.ignore(10000, '\n');

    CodigoResultado resAct = actualizarVehiculo(id, nuevosDatos);
    mostrarMensajeResultadoVehiculo(resAct, "Vehiculo actualizado exitosamente.");
}

void uiEliminarVehiculo(){
    limpiar();
    cout << "=== ELIMINAR VEHICULO ===" << endl;
    int id = 0;
    cout << "Ingrese el ID del vehiculo a eliminar: ";
    if (!(cin >> id)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return;
    }

    if (!pedirConfirmacion("\nConfirma dar de baja este vehiculo?")) {
        cin.ignore(10000, '\n');
        cout << "\nOperacion cancelada." << endl;
        return;
    }
    cin.ignore(10000, '\n');

    CodigoResultado res = eliminarVehiculo(id);
    mostrarMensajeResultadoVehiculo(res, "Vehiculo dado de baja correctamente.");
}

void uiListarVehiculos(){
    limpiar();
    Vehiculo resultados[MAX_RESULTADOS];
    int cantidad = 0;
    bool hayMas = false;

    CodigoResultado res = listarVehiculos(resultados, cantidad, hayMas);
    if (res == RES_OK) {
        mostrarListaVehiculos(resultados, cantidad, hayMas);
    } else {
        mostrarMensajeResultadoVehiculo(res, "");
    }
}

//Mecanicos UI
void menuMecánicos (){
    cout << "╔═══════════════════════════════════════════╗" << endl;
    cout << "║            GESTIÓN DE MECÁNICOS           ║" << endl;
    cout << "╠═══════════════════════════════════════════╣" << endl;
    cout << "║ 1. Registrar mecánico                     ║" << endl;
    cout << "║ 2. Buscar por ID                          ║" << endl;
    cout << "║ 3. Listar todos (activos y de baja)       ║" << endl;
    cout << "║ 4. Dar de baja mecánico                   ║" << endl;
    cout << "║ 0. Volver al menú principal               ║" << endl;
    cout << "╚═══════════════════════════════════════════╝" << endl;
    cout << "Seleccione una opcion: ";
}

void uiRegistrarMecanico(){
    limpiar();
    cout << "=== REGISTRAR NUEVO MECANICO ===" << endl;
    Mecanico nuevo;

    // Limpiamos el salto de linea antes de usar getline
    cin.ignore(10000, '\n');
    cout << "Nombre del Mecanico: "; cin.getline(nuevo.nombre, 100);
    cout << "Cedula: "; cin >> nuevo.cedula;
    cout << "Especialidad (MOTOR, FRENOS, ELECTRICIDAD, SUSPENSION, GENERAL): "; cin >> nuevo.especialidad;
    cout << "Fecha de Ingreso (YYYY-MM-DD): "; cin >> nuevo.fechaIngreso;

    if (!pedirConfirmacion("\n¿Confirmar registro del mecánico?")) {
        cout << "\nRegistro cancelado." << endl;
        cin.ignore(10000, '\n'); pausar(); return;
    }
    cin.ignore(10000, '\n');

    int idAsignado = 0;
    CodigoResultado res = registrarMecanico(nuevo, idAsignado);
    if (res == RES_OK) {
        cout << "\n✓ Mecánico '" << nuevo.nombre << "' registrado exitosamente con ID #" << idAsignado << "." << endl;
    } else if (res == RES_DUPLICADO) {
        cout << "\nERROR: Ya existe un mecánico activo con esa cédula." << endl;
    } else {
        cout << "\nERROR: Datos inválidos (verifique cédula, fecha YYYY-MM-DD y especialidad en MAYÚSCULAS)." << endl;
    }
    pausar();
}

void uiBuscarMecanicoID(){
    limpiar();
    cout << "=== BUSCAR MECANICO POR ID ===" << endl;
    int id;
    cout << "Ingrese el ID del mecánico: ";
    if (!(cin >> id)){
        cin.clear();
        cin.ignore(10000, '\n');
        return;
    }

    // Limpiamos el búfer despues de cin para evitar errores
    cin.ignore(10000, '\n');
    
    Mecanico m;
    CodigoResultado res = ObtenerMecanicoPorID(id, m);
    if (res == RES_OK || res == RES_ELIMINADO) {
        cout << "\n--- MECÁNICO ENCONTRADO ---" << endl;
        cout << "ID          : #" << m.id << endl;
        cout << "Nombre      : " << m.nombre << (m.eliminado ? " [DADO DE BAJA]" : " [ACTIVO]") << endl;
        cout << "Cédula      : " << m.cedula << endl;
        cout << "Especialidad: " << m.especialidad << endl;
        cout << "Ingreso     : " << m.fechaIngreso << endl;
        cout << "Órdenes Ab. : " << ContarOrdenesAbiertasMecanico(m.id) << endl;
    } else {
        cout << "\nERROR: No existe ningún mecánico con el ID #" << id << "." << endl;
    }
    pausar();
}

void uiListarMecanicos(){
    limpiar();
    Mecanico lista[MAX_RESULTADOS];
    int cantidad = 0;
    bool hayMas  = false;

    if (listarMecanicos(lista, cantidad, hayMas) == RES_OK){
        cout << "\n=== LISTADO DE MECANICOS (" << cantidad << ") ===" << endl;
        for (int i = 0; i < cantidad; i++){
            cout << "----------------------------------------" << endl;
            cout << "ID          : #" << lista[i].id << endl;
            cout << "Nombre      : " << lista[i].nombre << (lista[i].eliminado ? " (BAJA)" : "") << endl;
            cout << "Cédula      : " << lista[i].cedula << endl;
            cout << "Especialidad: " << lista[i].especialidad << endl;
            cout << "Órdenes Ab. : " << ContarOrdenesAbiertasMecanico(lista[i].id) << endl;
        }
        if (hayMas) cout << "\n[!] Hay más mecánicos en disco (mostrando los primeros " << MAX_RESULTADOS << ")." << endl;
    } else {
        cout << "\nNo hay mecánicos registrados en el sistema." << endl;
    }
    cin.ignore(10000, '\n');
    pausar();
}

void uiDarDeBajaMecanico() {
    limpiar();
    cout << "=== DAR DE BAJA MECÁNICO ===" << endl;
    int id;
    cout << "Ingrese el ID del mecánico a dar de baja: ";
    if (!(cin >> id)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    if (!pedirConfirmacion("\n¿Confirmar la baja del mecánico?")) {
        cout << "\nOperación cancelada." << endl;
        cin.ignore(10000, '\n'); pausar(); return;
    }
    cin.ignore(10000, '\n');

    CodigoResultado res = DarDeBajaMecanico(id);
    if (res == RES_OK) {
        cout << "\n✓ Mecánico dado de baja exitosamente. Su historial en órdenes cerradas se conserva." << endl;
    } else if (res == RES_TIENE_RELACIONES) {
        cout << "\nERROR: El mecánico tiene órdenes ABIERTAS y no puede darse de baja hasta cerrarlas." << endl;
    } else if (res == RES_ELIMINADO) {
        cout << "\nAVISO: Ese mecánico ya se encontraba dado de baja." << endl;
    } else {
        cout << "\nERROR: No existe ningún mecánico con el ID #" << id << "." << endl;
    }
    pausar();
}

//Repuestos UI
void menuRepuestos () {
    cout << "╔═══════════════════════════════════════════╗" << endl;
    cout << "║          INVENTARIO DE REPUESTOS          ║" << endl;
    cout << "╠═══════════════════════════════════════════╣" << endl;
    cout << "║ 1. Registrar repuesto                     ║" << endl;
    cout << "║ 2. Buscar repuesto (ID / Código / Nombre) ║" << endl;
    cout << "║ 3. Registrar entrada de mercancía         ║" << endl;
    cout << "║ 4. Listar todos los repuestos             ║" << endl;
    cout << "║ 5. Cambiar precio                         ║" << endl;
    cout << "║ 6. Eliminar repuesto                      ║" << endl;
    cout << "║ 0. Volver al menú principal               ║" << endl;
    cout << "╚═══════════════════════════════════════════╝" << endl;
    cout << "Seleccione una opcion: ";
}

// Funcion auxiliar para mostrar un repuesto individual con su puntero
void mostrarRepuesto(const Repuesto &r) {
    cout << "----------------------------------------" << endl;
    cout << " ID           : " << r.id << endl;
    cout << " Código       : " << r.codigo << endl;
    cout << " Nombre       : " << r.nombre << endl;
    cout << " Marca        : " << r.marca << endl;
    cout << " Precio Unit. : $" << r.precio << endl;
    cout << " Stock Actual : " << r.stock << " (Mínimo: " << r.stockMinimo << ")";

    // Alerta de bajo stock
    if (r.stock <= r.stockMinimo) {
        cout << " <-- [ALERTA: BAJO STOCK]";
    }
    cout << endl;
}

void uiRegistrarRepuesto() {
    limpiar();
    cout << "=== REGISTRAR NUEVO REPUESTO ===" << endl;
    Repuesto nuevo;

    cout << "Código (único, sin espacios): ";
    cin >> nuevo.codigo;

    // Limpiamos el salto de linea para leer nombres con espacios
    cin.ignore(10000, '\n');

    cout << "Nombre del repuesto: "; cin.getline(nuevo.nombre, 100);
    cout << "Marca: "; cin.getline(nuevo.marca, 50);

    cout << "Precio unitario (>0): "; 
    if (!(cin >> nuevo.precio)) { cin.clear(); cin.ignore(10000, '\n'); nuevo.precio = 0.0f; }
    
    cout << "Stock inicial (>= 0): "; 
    if (!(cin >> nuevo.stock)) { cin.clear(); cin.ignore(10000, '\n'); nuevo.stock = -1; }
    
    cout << "Stock mínimo para alerta (>= 0): "; 
    if (!(cin >> nuevo.stockMinimo)) { cin.clear(); cin.ignore(10000, '\n'); nuevo.stockMinimo = -1; }
    
    if (!pedirConfirmacion("\n¿Confirmar registro del repuesto?")) {
        cout << "\nRegistro cancelado." << endl;
        cin.ignore(10000, '\n'); pausar(); return;
    }
    cin.ignore(10000, '\n');

    int idAsignado = 0;
    CodigoResultado res = registrarRepuesto(nuevo, idAsignado);
    if (res == RES_OK) {
        cout << "\n✓ Repuesto '" << nuevo.nombre << "' registrado con ID #" << idAsignado << "." << endl;
    } else if (res == RES_DUPLICADO) {
        cout << "\nERROR: El código '" << nuevo.codigo << "' ya existe en el inventario activo." << endl;
    } else {
        cout << "\nERROR: Datos inválidos (verifique precio > 0 y stock >= 0)." << endl;
    }
    pausar();
}

void uiBuscarRepuesto() {
    limpiar();
    cout << "=== BUSCAR REPUESTO ===" << endl;
    int op = 0;
    cout << "Seleccione el modo de búsqueda:" << endl;
    cout << "1. Buscar por ID" << endl;
    cout << "2. Buscar por Código exacto" << endl;
    cout << "3. Buscar por Nombre parcial" << endl;
    cout << "Opción: ";
    if (!(cin >> op)){
        cin.clear();
        cin.ignore(10000, '\n');
        return;
    }

    switch (op) {
        case 1: {
            int idBuscado;
            cout << "Ingrese el ID del repuesto: ";
            if (!(cin >> idBuscado)) { cin.clear(); cin.ignore(10000, '\n'); break; }
            cin.ignore(10000, '\n');
            Repuesto r;
            CodigoResultado res = buscarRepuestoPorID(idBuscado, r);
            if (res == RES_OK) mostrarRepuesto(r);
            else if (res == RES_ELIMINADO) cout << "\nAVISO: El repuesto ID #" << idBuscado << " fue eliminado." << endl;
            else cout << "\nERROR: No existe repuesto con ID #" << idBuscado << "." << endl;
            break;
        }
        case 2: {
            char codigoBuscado[20];
            cout << "Ingrese el código exacto: ";
            cin >> codigoBuscado;
            cin.ignore(10000, '\n');

            Repuesto r;
            if (buscarRepuestoPorCodigo(codigoBuscado, r) == RES_OK) mostrarRepuesto(r);
            else cout << "\nERROR: No se encontró repuesto activo con código '" << codigoBuscado << "'." << endl;
            break;
        }
        case 3: {
            char sub[100];
            cin.ignore(10000, '\n');
            cout << "Ingrese parte del nombre del repuesto: ";
            cin.getline(sub, 100);

            Repuesto resLista[MAX_RESULTADOS];
            int cant = 0; bool hayMas = false;
            if (buscarRepuestosPorNombreParcial(sub, resLista, cant, hayMas) == RES_OK) {
                for (int i = 0; i < cant; i++) mostrarRepuesto(resLista[i]);
                if (hayMas) cout << "\n[!] Hay más coincidencias en disco." << endl;
            } else {
                cout << "\nNo se encontraron repuestos con ese nombre." << endl;
            }
            break;
        }
        default: {
            cin.ignore(10000, '\n');
            cout << "\nOpción de búsqueda inválida." << endl;
            break;
        }
    }
    pausar();
}

void uiEntradaMercancia() {
    limpiar();
    cout << "=== REGISTRAR ENTRADA DE MERCANCÍA ===" << endl;
    int id, cantidad;

    cout << "Ingrese el ID del repuesto: ";
    if (!(cin >> id)){
        cin.clear();
        cin.ignore(10000, '\n');
        return;
    }
    cout << "Ingrese la cantidad de unidades que ingresan (> 0): ";
    if (!(cin >> cantidad)) { cin.clear(); cin.ignore(10000, '\n'); return; }
    cin.ignore(10000, '\n');

    int nuevoStock = 0;
    CodigoResultado res = registrarEntradaMercancia(id, cantidad, nuevoStock);
    if (res == RES_OK) {
        cout << "\n✓ Entrada registrada en disco. Nuevo stock: " << nuevoStock << " unidades." << endl;
    } else if (res == RES_ELIMINADO) {
        cout << "\nERROR: El repuesto fue eliminado." << endl;
    } else if (res == RES_NO_EXISTE) {
        cout << "\nERROR: No existe un repuesto con ID #" << id << "." << endl;
    } else {
        cout << "\nERROR: La cantidad debe ser mayor a 0." << endl;
    }
    pausar();
}

void uiListarRepuestos() {
    limpiar();
    Repuesto lista[MAX_RESULTADOS];
    int cant = 0; bool hayMas = false;

    if (listarRepuestosActivos(lista, cant, hayMas) == RES_OK) {
        cout << "=== INVENTARIO DE REPUESTOS (" << cant << ") ===" << endl;
        for (int i = 0; i < cant; i++) mostrarRepuesto(lista[i]);
        if (hayMas) cout << "\n[!] Hay más repuestos en disco (mostrando los primeros " << MAX_RESULTADOS << ")." << endl;
    } else {
        cout << "\nNo hay repuestos activos en el inventario." << endl;
    }
    cin.ignore(10000, '\n');
    pausar();
}

void uiCambiarPrecioRepuesto() {
    limpiar();
    cout << "=== CAMBIAR PRECIO DE REPUESTO ===" << endl;
    int id; float precio;
    cout << "ID del repuesto: ";
    if (!(cin >> id)) { cin.clear(); cin.ignore(10000, '\n'); return; }
    cout << "Nuevo precio (> 0): ";
    if (!(cin >> precio)) { cin.clear(); cin.ignore(10000, '\n'); return; }
    cin.ignore(10000, '\n');

    CodigoResultado res = cambiarPrecioRepuesto(id, precio);
    if (res == RES_OK) {
        cout << "\n✓ Precio actualizado en disco a $" << precio << " (no afecta órdenes históricas)." << endl;
    } else {
        cout << "\nERROR: Verifique que el repuesto exista, esté activo y el precio sea > 0." << endl;
    }
    pausar();
}

void uiEliminarRepuesto() {
    limpiar();
    cout << "=== ELIMINAR REPUESTO (BORRADO LÓGICO) ===" << endl;
    int id;
    cout << "ID del repuesto a eliminar: ";
    if (!(cin >> id)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    if (!pedirConfirmacion("\n¿Confirmar eliminación del repuesto?")) {
        cout << "\nOperación cancelada." << endl;
        cin.ignore(10000, '\n'); pausar(); return;
    }
    cin.ignore(10000, '\n');

    CodigoResultado res = eliminarRepuesto(id);
    if (res == RES_OK) {
        cout << "\n✓ Repuesto marcado como eliminado lógicamente." << endl;
    } else if (res == RES_TIENE_RELACIONES) {
        cout << "\nERROR: El repuesto figura en el detalle de una o más órdenes y no puede eliminarse." << endl;
    } else {
        cout << "\nERROR: El repuesto no existe o ya fue eliminado." << endl;
    }
    pausar();
}

//Ordenes UI

void menuÓrdenes (){
    cout << "╔═══════════════════════════════════════════╗" << endl;
    cout << "║            ÓRDENES DE SERVICIO            ║" << endl;
    cout << "╠═══════════════════════════════════════════╣" << endl;
    cout << "║ 1. Abrir orden                            ║" << endl;
    cout << "║ 2. Agregar repuesto a orden               ║" << endl;
    cout << "║ 3. Quitar repuesto de orden               ║" << endl;
    cout << "║ 4. Cerrar orden                           ║" << endl;
    cout << "║ 5. Anular orden                           ║" << endl;
    cout << "║ 6. Ver detalle de orden                   ║" << endl;
    cout << "║ 7. Listar órdenes                         ║" << endl;
    cout << "║ 0. Volver al menú principal               ║" << endl;
    cout << "╚═══════════════════════════════════════════╝" << endl;
    cout << "Seleccione una opcion: ";
}

void mostrarMensajeResultadoOrden(CodigoResultado res, const char* msgExito){
    switch (res) {
        case RES_OK:
            cout << "\n[OK] " << msgExito << endl;
            break;
        case RES_DATOS_INVALIDOS:
            cout << "\n[ERROR] Datos invalidos. Verifique IDs, fecha (YYYY-MM-DD), kilometraje, cantidad o descripcion." << endl;
            break;
        case RES_NO_EXISTE:
            cout << "\n[AVISO] No se encontro la orden o el registro solicitado." << endl;
            break;
        case RES_VEHICULO_NO_EXISTE:
            cout << "\n[ERROR] El vehiculo indicado no existe." << endl;
            break;
        case RES_VEHICULO_ELIMINADO:
            cout << "\n[ERROR] El vehiculo indicado esta dado de baja." << endl;
            break;
        case RES_MECANICO_NO_EXISTE:
            cout << "\n[ERROR] El mecanico indicado no existe." << endl;
            break;
        case RES_MECANICO_DE_BAJA:
            cout << "\n[ERROR] El mecanico indicado esta dado de baja." << endl;
            break;
        case RES_ORDEN_YA_ABIERTA:
            cout << "\n[ERROR] El vehiculo ya posee una orden ABIERTA." << endl;
            break;
        case RES_LIMITE_ORDENES_MECANICO:
            cout << "\n[ERROR] El mecanico ya alcanzo el limite de 3 ordenes ABIERTAS." << endl;
            break;
        case RES_KM_MENOR:
            cout << "\n[ERROR] El kilometraje de ingreso es menor al kilometraje actual del vehiculo." << endl;
            break;
        case RES_ORDEN_NO_ABIERTA:
            cout << "\n[ERROR] La orden no esta ABIERTA y no permite esa operacion." << endl;
            break;
        case RES_ORDEN_YA_ANULADA:
            cout << "\n[AVISO] La orden ya se encuentra ANULADA." << endl;
            break;
        case RES_REPUESTO_NO_EXISTE:
            cout << "\n[ERROR] El repuesto indicado no existe." << endl;
            break;
        case RES_REPUESTO_ELIMINADO:
            cout << "\n[ERROR] El repuesto indicado esta dado de baja." << endl;
            break;
        case RES_STOCK_INSUFICIENTE:
            cout << "\n[ERROR] Stock insuficiente para completar la cantidad solicitada." << endl;
            break;
        case RES_LIMITE_DETALLES:
            cout << "\n[ERROR] Se alcanzo el limite maximo de repuestos por orden." << endl;
            break;
        case RES_DETALLE_VACIO_SIN_MANO_OBRA:
            cout << "\n[ERROR] No se puede cerrar una orden sin repuestos y con mano de obra igual a 0." << endl;
            break;
        case RES_ERROR_ARCHIVO:
            cout << "\n[ERROR] Error de lectura/escritura en los archivos del sistema." << endl;
            break;
        default:
            cout << "\n[ERROR] Operacion no completada (codigo: " << res << ")." << endl;
            break;
    }
}

void uiAbrirOrden(){
    limpiar();
    cout << "=== ABRIR ORDEN DE SERVICIO ===" << endl;
    cout << "(Escriba CANCELAR en la descripcion para abortar)" << endl;

    int idV = 0, idM = 0, km = 0;
    char fecha[11]{}, falla[200]{};

    cout << "ID del vehiculo: ";
    if (!(cin >> idV)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    cout << "ID del mecanico: ";
    if (!(cin >> idM)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    cout << "Kilometraje de ingreso: ";
    if (!(cin >> km)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    cout << "Fecha (YYYY-MM-DD): ";
    cin >> fecha;
    cin.ignore(10000, '\n');

    cout << "Descripcion de la falla: ";
    cin.getline(falla, 200);
    if (esCancelar(falla)) {
        cout << "\nApertura cancelada por el usuario." << endl;
        return;
    }

    Vehiculo v{};
    CodigoResultado resV = buscarVehiculoPorID(idV, v, nullptr);
    if (resV != RES_OK) {
        mostrarMensajeResultadoOrden(resV == RES_ELIMINADO ? RES_VEHICULO_ELIMINADO : RES_VEHICULO_NO_EXISTE, "");
        return;
    }

    Mecanico m{};
    CodigoResultado resM = ObtenerMecanicoPorID(idM, m, nullptr);
    if (resM != RES_OK) {
        mostrarMensajeResultadoOrden(resM == RES_ELIMINADO ? RES_MECANICO_DE_BAJA : RES_MECANICO_NO_EXISTE, "");
        return;
    }

    OrdenServicio ordenAbierta{};
    if (buscarOrdenAbiertaVehiculo(idV, ordenAbierta) == RES_OK) {
        cout << "\nERROR: El vehiculo '" << v.placa << "' ya tiene la orden #" << ordenAbierta.id << " ABIERTA." << endl;
        return;
    }

    if (ContarOrdenesAbiertasMecanico(idM) >= 3) {
        cout << "\nERROR: El mecanico '" << m.nombre << "' ya tiene 3 ordenes abiertas." << endl;
        return;
    }

    if (km < v.kilometraje) {
        cout << "\nERROR: El kilometraje de ingreso (" << km << ") es menor al registrado (" << v.kilometraje << " km)." << endl;
        return;
    }

    if (!pedirConfirmacion("\nConfirmar la apertura de la orden?")) {
        cin.ignore(10000, '\n');
        cout << "\nApertura cancelada." << endl;
        return;
    }
    cin.ignore(10000, '\n');

    int idAsignado = 0;
    CodigoResultado res = abrirOrden(idV, idM, fecha, falla, km, idAsignado);
    mostrarMensajeResultadoOrden(res, "Orden abierta exitosamente.");
    if (res == RES_OK) {
        cout << "ID de orden asignado: #" << idAsignado << endl;
    }
}

void uiAgregarRepuestoOrden(){
    limpiar();
    cout << "=== AGREGAR REPUESTO A ORDEN ===" << endl;
    int idO = 0, idR = 0, cant = 0;

    cout << "ID de la orden: ";
    if (!(cin >> idO)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    cout << "ID del repuesto: ";
    if (!(cin >> idR)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    cout << "Cantidad: ";
    if (!(cin >> cant)) { cin.clear(); cin.ignore(10000, '\n'); return; }
    cin.ignore(10000, '\n');

    OrdenServicio o{};
    CodigoResultado resO = buscarOrdenPorID(idO, o, nullptr);
    if (resO != RES_OK) {
        mostrarMensajeResultadoOrden(resO, "");
        return;
    }

    if (!compararCadenasExactas(o.estado, "ABIERTA")) {
        cout << "\nERROR: La orden #" << idO << " esta " << o.estado << " y no puede modificarse." << endl;
        return;
    }

    Repuesto r{};
    CodigoResultado resR = buscarRepuestoPorID(idR, r, nullptr);
    if (resR != RES_OK) {
        mostrarMensajeResultadoOrden(resR == RES_ELIMINADO ? RES_REPUESTO_ELIMINADO : RES_REPUESTO_NO_EXISTE, "");
        return;
    }

    if (r.stock < cant) {
        cout << "\nERROR: Stock insuficiente de '" << r.nombre
             << "'. Disponible: " << r.stock << ", solicitado: " << cant << "." << endl;
        return;
    }

    CodigoResultado res = agregarRepuestoAOrden(idO, idR, cant);
    mostrarMensajeResultadoOrden(res, "Repuesto agregado correctamente a la orden.");
}

void uiQuitarRepuestoOrden(){
    limpiar();
    cout << "=== QUITAR REPUESTO DE ORDEN ===" << endl;
    int idO = 0, idR = 0;

    cout << "ID de la orden: ";
    if (!(cin >> idO)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    cout << "ID del repuesto: ";
    if (!(cin >> idR)) { cin.clear(); cin.ignore(10000, '\n'); return; }
    cin.ignore(10000, '\n');

    OrdenServicio o{};
    CodigoResultado resO = buscarOrdenPorID(idO, o, nullptr);
    if (resO == RES_OK && !compararCadenasExactas(o.estado, "ABIERTA")) {
        cout << "\nERROR: La orden #" << idO << " esta " << o.estado << " y no puede modificarse." << endl;
        return;
    }

    CodigoResultado res = quitarRepuestoDeOrden(idO, idR);
    mostrarMensajeResultadoOrden(res, "Repuesto quitado y stock devuelto al inventario.");
}

void uiCerrarOrden(){
    limpiar();
    cout << "=== CERRAR ORDEN ===" << endl;
    int idO = 0;
    float manoObra = 0.0f;

    cout << "ID de la orden: ";
    if (!(cin >> idO)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    cout << "Costo de mano de obra: ";
    if (!(cin >> manoObra)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    char fechaActual[11]{};
    obtenerFechaActualISO(fechaActual, 11);
    cout << "Fecha de cierre a registrar (actual): " << fechaActual << endl;

    if (!pedirConfirmacion("\nConfirmar el cierre de la orden?")) {
        cin.ignore(10000, '\n');
        cout << "\nCierre cancelado." << endl;
        return;
    }
    cin.ignore(10000, '\n');

    CodigoResultado res = cerrarOrden(idO, manoObra, fechaActual);
    mostrarMensajeResultadoOrden(res, "Orden cerrada exitosamente.");
}

void uiAnularOrden(){
    limpiar();
    cout << "=== ANULAR ORDEN ===" << endl;
    int idO = 0;

    cout << "ID de la orden a anular: ";
    if (!(cin >> idO)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    if (!pedirConfirmacion("\nConfirmar la anulacion de la orden? (Se devolvera el stock al inventario)")) {
        cin.ignore(10000, '\n');
        cout << "\nAnulacion cancelada." << endl;
        return;
    }
    cin.ignore(10000, '\n');

    CodigoResultado res = anularOrden(idO);
    mostrarMensajeResultadoOrden(res, "Orden anulada y stock devuelto al inventario.");
}

void uiVerDetalleOrden() {
    limpiar();
    cout << "=== VER DETALLE ORDEN ===" << endl;
    int idO = 0;

    cout << "Ingrese el ID de la orden: ";
    if (!(cin >> idO)) { cin.clear(); cin.ignore(10000, '\n'); return; }
    cin.ignore(10000, '\n');

    OrdenServicio o{};
    CodigoResultado resO = buscarOrdenPorID(idO, o, nullptr);
    if (resO != RES_OK) {
        mostrarMensajeResultadoOrden(resO, "");
        return;
    }

    Vehiculo v{};
    bool tieneVehiculo = (buscarVehiculoPorID(o.idVehiculo, v, nullptr) == RES_OK);

    Mecanico m{};
    bool tieneMecanico = (persistenciaLeerMecanicoPorID(o.idMecanico, m, nullptr) == RES_OK);

    cout << "\n------------------------------------------------------------" << endl;
    cout << "ORDEN DE SERVICIO #" << o.id << endl;
    cout << "------------------------------------------------------------" << endl;
    cout << "Estado   : " << o.estado << " | Apertura: " << o.fechaApertura;
    if (compararCadenasExactas(o.estado, "CERRADA")) {
        cout << " | Cierre: " << o.fechaCierre;
    }
    cout << endl;

    if (tieneVehiculo) {
        cout << "Vehiculo : " << v.placa << " - " << v.marca << " " << v.modelo
             << " (" << v.anio << ") | Km ingreso: " << o.kilometrajeIngreso << " km" << endl;
        cout << "Dueno    : " << v.nombrePropietario << endl;
    } else {
        cout << "Vehiculo ID: #" << o.idVehiculo << endl;
    }

    if (tieneMecanico) {
        cout << "Mecanico : " << m.nombre << " (" << m.especialidad << ")" << endl;
    } else {
        cout << "Mecanico ID: #" << o.idMecanico << endl;
    }

    cout << "Falla    : " << o.descripcionFalla << endl;
    cout << "------------------------------------------------------------" << endl;
    cout << "ID Rep. | Repuesto               | Cant | P.Unit  | Subtotal" << endl;
    cout << "------------------------------------------------------------" << endl;

    float sumaRepuestos = 0.0f;
    for (int i = 0; i < o.numDetalles && i < MAX_DETALLES_ORDEN; i++) {
        Repuesto rep{};
        const char* nombreRep = "Repuesto";
        if (persistenciaLeerRepuestoPorID(o.detalles[i].idRepuesto, rep, nullptr) == RES_OK) {
            nombreRep = rep.nombre;
        }
        float subTotalLinea = static_cast<float>(o.detalles[i].cantidad) * o.detalles[i].precioUnitario;
        sumaRepuestos += subTotalLinea;

        cout << "  #" << o.detalles[i].idRepuesto << "    | "
             << nombreRep << " |  "
             << o.detalles[i].cantidad << "   |  "
             << o.detalles[i].precioUnitario << "  |  "
             << subTotalLinea << endl;
    }

    cout << "------------------------------------------------------------" << endl;
    cout << "Subtotal repuestos : $" << sumaRepuestos << endl;
    cout << "Mano de obra       : $" << o.manoObra << endl;
    cout << "TOTAL A PAGAR      : $" << calcularTotalOrden(o) << endl;
    cout << "------------------------------------------------------------" << endl;
}

void uiListarOrdenes() {
    limpiar();
    cout << "=== LISTAR ORDENES ===" << endl;
    cout << "1. Listar por Estado (ABIERTA, CERRADA, ANULADA)" << endl;
    cout << "2. Listar por Vehiculo (Historial)" << endl;
    cout << "Seleccione una opcion: ";

    int op = 0;
    if (!(cin >> op)) { cin.clear(); cin.ignore(10000, '\n'); return; }

    OrdenServicio lista[MAX_RESULTADOS];
    int cantidad = 0;
    bool hayMas = false;

    if (op == 1) {
        char estadoBuscado[15]{};
        cout << "Ingrese el estado (ABIERTA / CERRADA / ANULADA): ";
        cin >> setw(15) >> estadoBuscado;
        cin.ignore(10000, '\n');

        CodigoResultado res = listarOrdenesPorEstado(estadoBuscado, lista, cantidad, hayMas);
        if (res == RES_OK && cantidad > 0) {
            char estadoNorm[15]{};
            copiarEnMayusculas(estadoNorm, estadoBuscado, 15);
            cout << "\n--- ORDENES CON ESTADO: " << estadoNorm << " (" << cantidad << ") ---" << endl;
            for (int i = 0; i < cantidad; i++) {
                Vehiculo v{};
                bool okV = (buscarVehiculoPorID(lista[i].idVehiculo, v, nullptr) == RES_OK);
                cout << "Orden #" << lista[i].id
                     << " | Vehiculo: #" << lista[i].idVehiculo
                     << " (" << (okV ? v.placa : "N/D") << ")"
                     << " | Apertura: " << lista[i].fechaApertura
                     << " | Total: $" << calcularTotalOrden(lista[i]) << endl;
            }
            if (hayMas) {
                cout << "[AVISO] Existen mas ordenes registradas (limite de " << MAX_RESULTADOS << " por consulta)." << endl;
            }
        } else {
            mostrarMensajeResultadoOrden(res, "");
        }
    } else if (op == 2) {
        int idV = 0;
        cout << "Ingrese el ID del vehiculo: ";
        if (!(cin >> idV)) { cin.clear(); cin.ignore(10000, '\n'); return; }
        cin.ignore(10000, '\n');

        CodigoResultado res = listarOrdenesPorVehiculo(idV, lista, cantidad, hayMas);
        if (res == RES_OK && cantidad > 0) {
           Vehiculo v{};
            bool okV = (buscarVehiculoPorID(idV, v, nullptr) == RES_OK);
            cout << "\n--- HISTORIAL DE ORDENES DEL VEHICULO #" << idV
                 << (okV ? (string(" (") + v.placa + " - " + v.marca + " " + v.modelo + ")") : string(""))
                 << " (" << cantidad << ") ---" << endl;
            for (int i = 0; i < cantidad; i++) {
                Mecanico m{};
                bool okM = (persistenciaLeerMecanicoPorID(lista[i].idMecanico, m, nullptr) == RES_OK);
                cout << "Orden #" << lista[i].id
                     << " | Estado: " << lista[i].estado
                     << " | Apertura: " << lista[i].fechaApertura
                     << " | Mecanico: " << (okM ? m.nombre : "N/D")
                     << " | Total: $" << calcularTotalOrden(lista[i]) << endl;
            }
        } else {
            mostrarMensajeResultadoOrden(res, "");
        }
    } else {
        cin.ignore(10000, '\n');
        cout << "\nOpcion invalida." << endl;
    }
}

// ------------------------- REPORTES Y MANTENIMIENTO UI -------------------------

void menuReportes() {
    cout << "╔═══════════════════════════════════════════╗" << endl;
    cout << "║                 REPORTES                  ║" << endl;
    cout << "╠═══════════════════════════════════════════╣" << endl;
    cout << "║ 1. Historial de vehículo (por placa)      ║" << endl;
    cout << "║ 2. Top 10 repuestos más utilizados        ║" << endl;
    cout << "║ 3. Facturación por mecánico               ║" << endl;
    cout << "║ 0. Volver al menú principal               ║" << endl;
    cout << "╚═══════════════════════════════════════════╝" << endl;
    cout << "Seleccione una opción: ";
}

void menuMantenimiento() {
    cout << "╔═══════════════════════════════════════════╗" << endl;
    cout << "║               MANTENIMIENTO               ║" << endl;
    cout << "╠═══════════════════════════════════════════╣" << endl;
    cout << "║ 1. Verificar integridad del sistema       ║" << endl;
    cout << "║ 2. Crear respaldo (Backup)                ║" << endl;
    cout << "║ 0. Volver al menú principal               ║" << endl;
    cout << "╚═══════════════════════════════════════════╝" << endl;
    cout << "Seleccione una opción: ";
}

void uiReporteHistorialVehiculo() {
    char placa[10]{};
    cout << "Ingrese la placa del vehículo: ";
    cin >> setw(10) >> placa;
    cin.ignore(10000, '\n');
    reporteHistorialVehiculo(placa);
}

void uiVerificarIntegridad() {
    cout << "\n=== VERIFICANDO INTEGRIDAD DE ARCHIVOS BINARIOS ===" << endl;
    ResultadoIntegridad res = ejecutarVerificacionIntegridad();

    int mostrables = (res.totalProblemas < 100) ? res.totalProblemas : 100;
    for (int i = 0; i < mostrables; i++) {
        cout << res.problemas[i].descripcion << endl;
    }

    cout << "\n╔═══════════════════════════════════════════════════════╗" << endl;
    cout << "║         REPORTE DE INTEGRIDAD DEL SISTEMA             ║" << endl;
    cout << "╠═══════════════════════════════════════════════════════╣" << endl;
    cout << "║ Vehículos verificados : " << res.numVehiculos   << "\t\t\t\t║" << endl;
    cout << "║ Mecánicos verificados : " << res.numMecanicos   << "\t\t\t\t║" << endl;
    cout << "║ Repuestos verificados : " << res.numRepuestos   << "\t\t\t\t║" << endl;
    cout << "║ Órdenes verificadas   : " << res.numOrdenes     << "\t\t\t\t║" << endl;
    cout << "║                                                       ║" << endl;
    cout << "║ Problemas encontrados : " << res.totalProblemas << "\t\t\t\t║" << endl;
    if (res.totalProblemas == 0) {
        cout << "║ Estado: SISTEMA ÍNTEGRO                               ║" << endl;
    } else {
        cout << "║ Estado: SISTEMA CON INCONSISTENCIAS                   ║" << endl;
    }
    cout << "╚═══════════════════════════════════════════════════════╝" << endl;
}

void uiErrorInicializacionSistema() {
    cout << "ERROR CRÍTICO: No se pudieron inicializar los archivos en 'datos/'." << endl;
}

void uiConfigurarTallerInicial(Taller &datosTaller) {
    cout << "=== CONFIGURACIÓN INICIAL DEL TALLER (PRIMER ARRANQUE) ===" << endl;
    cout << "Nombre del taller: "; cin.getline(datosTaller.nombre, 100);
    cout << "RIF: ";               cin.getline(datosTaller.rif, 20);
    cout << "Dirección: ";         cin.getline(datosTaller.direccion, 200);
    cout << "Teléfono: ";          cin.getline(datosTaller.telefono, 20);
    guardarTaller(datosTaller);
    cout << "\n✓ Datos del taller guardados en '" << RUTA_TALLER << "'." << endl;
    pausar();
}

void uiOpcionInvalida() {
    cout << "Opcion invalida." << endl;
}

void uiOpcionPrincipalInvalida() {
    cout << "Escoja una opción válida (0-6).\n" << endl;
}

void uiMensajeSalida() {
    cout << "Cerrando programa. Hasta pronto..." << endl;
}

void uiTallerCargado(const Taller &datosTaller) {
    cout << "\n✓ Taller '" << datosTaller.nombre << "' cargado desde '" << RUTA_TALLER << "'." << endl;
    cout << "  /\\_/\\  " << endl;
    cout << "  ( o.o )  " << endl;
    cout << "   > ^ <   " << endl;
    pausar();
}

// ==================================================
//     PRE-POBLADO AUTOMÁTICO DE DATOS INICIALES 
// ==================================================

void prepoblarDatosIniciales() {
    // Si ya hay vehículos guardados en disco, no volvemos a pre-poblar
    if (persistenciaObtenerTotalRegistros(RUTA_VEHICULOS) > 0) {
        return;
    }

    // Datos del Taller (si no existe taller.bin)
    if (!existeArchivoTaller()) {
        Taller t;
        copiarCadenaSegura(t.nombre,    "Autoservicio El Wikiti", 100);
        copiarCadenaSegura(t.rif,       "J-12345678-9", 20);
        copiarCadenaSegura(t.direccion, "Av. Bella Vista, Maracaibo", 200);
        copiarCadenaSegura(t.telefono,  "0414-1234567", 20);
        guardarTaller(t);
    }

    int idTemp = 0;

    // Registrar 8 Vehículos
    const char* placas[8] = {"AB123CD", "XY987ZW", "CD456EF", "GH789IJ", "KL012MN", "OP345QR", "ST678UV", "WX901YZ"};
    const char* marcas[8] = {"Toyota", "Chevrolet", "Ford", "Mazda", "Hyundai", "Nissan", "Honda", "Kia"};
    const char* modelos[8] = {"Corolla", "Aveo", "Fiesta", "Mazda3", "Elantra", "Sentra", "Civic", "Rio"};
    int anios[8] = {2015, 2009, 2018, 2019, 2021, 2016, 2014, 2022};
    int kms[8]   = {44000, 128000, 30000, 50000, 20000, 65000, 89000, 15000};
    const char* duenos[8] = {"Maria Gonzalez", "Maria Gonzalez", "Carlos Perez", "Luis Gomez", "Ana Rivas", "Pedro Lara", "Sofia Mendoza", "Diego Torres"};
    const char* cedulas[8] = {"V-12345678", "V-12345678", "V-87654321", "V-22334455", "V-33445566", "V-19283746", "V-25678901", "V-28901234"};
    const char* telefonos[8] = {"0414-1112233", "0414-1112233", "0412-9998877", "0416-5554433", "0424-6667788", "0414-0001122", "0412-3334455", "0424-7778899"};

    for (int i = 0; i < 8; i++) {
        Vehiculo v;
        copiarCadenaSegura(v.placa, placas[i], 10);
        copiarCadenaSegura(v.marca, marcas[i], 50);
        copiarCadenaSegura(v.modelo, modelos[i], 50);
        v.anio        = anios[i];
        v.kilometraje = kms[i];
        copiarCadenaSegura(v.nombrePropietario, duenos[i], 100);
        copiarCadenaSegura(v.cedulaPropietario, cedulas[i], 20);
        copiarCadenaSegura(v.telefonoPropietario, telefonos[i], 20);
        agregarVehiculo(v, idTemp);
    }

    // Registrar 4 Mecánicos (El #4 será dado de baja después de sus órdenes cerradas)
    const char* nomMec[4] = {"Jose Perez", "Ana Villalobos", "Marco Delgado", "Luis Fuenmayor"};
    const char* cedMec[4] = {"V-11223344", "V-14556677", "V-16889900", "V-13445566"};
    const char* espMec[4] = {"FRENOS", "MOTOR", "ELECTRICIDAD", "SUSPENSION"};
    const char* fecMec[4] = {"2023-02-10", "2024-05-15", "2024-08-20", "2022-11-01"};

    for (int i = 0; i < 4; i++) {
        Mecanico m;
        copiarCadenaSegura(m.nombre, nomMec[i], 100);
        copiarCadenaSegura(m.cedula, cedMec[i], 20);
        copiarCadenaSegura(m.especialidad, espMec[i], 20);
        copiarCadenaSegura(m.fechaIngreso, fecMec[i], 11);
        registrarMecanico(m, idTemp);
    }

    // Registrar 12 Repuestos (Incluye variedad de precios y algunos con bajo stock)
    const char* codRep[12] = {"FRN-001", "FRN-014", "MOT-002", "MOT-009", "ELE-005", "SUS-010",
                              "MOT-015", "FRN-020", "ELE-012", "SUS-018", "GEN-001", "GEN-008"};
    const char* nomRep[12] = {"Pastillas de freno", "Liquido de frenos DOT4", "Filtro de aceite", "Bujia de encendido",
                              "Bateria 12V", "Amortiguador delantero", "Correa de tiempo", "Disco de freno",
                              "Bombillo LED H4", "Rotula de suspension", "Aceite sintetico 5W30", "Filtro de aire"};
    const char* marRep[12] = {"Bosch", "Wagner", "Mann", "NGK", "Duncan", "Monroe",
                              "Gates", "Brembo", "Philips", "Moog", "Castrol", "Fram"};
    float preRep[12] = {25.00f, 12.50f, 10.00f, 5.00f, 85.00f, 45.00f, 35.00f, 40.00f, 15.00f, 22.00f, 14.00f, 11.00f};
    int stkRep[12]   = {20, 15, 25, 40, 6, 12, 10, 14, 18, 10, 30, 5};
    int minRep[12]   = {5,  5,  5,  8,  4, 4,  3,  4,  5,  3,  6,  5};

    for (int i = 0; i < 12; i++) {
        Repuesto r;
        copiarCadenaSegura(r.codigo, codRep[i], 20);
        copiarCadenaSegura(r.nombre, nomRep[i], 100);
        copiarCadenaSegura(r.marca,  marRep[i], 50);
        r.precio      = preRep[i];
        r.stock       = stkRep[i];
        r.stockMinimo = minRep[i];
        registrarRepuesto(r, idTemp);
    }

    // Crear 10 Órdenes en los 3 estados (3 de ellas con 4 o más líneas)
    int idOrd = 0;

    // Orden #1 (CERRADA - 4 líneas) - Vehículo 1, Mecánico 1
    abrirOrden(1, 1, "2026-10-05", "Mantenimiento preventivo y frenos", 44500, idOrd);
    agregarRepuestoAOrden(idOrd, 1, 2);
    agregarRepuestoAOrden(idOrd, 2, 1);
    agregarRepuestoAOrden(idOrd, 3, 1);
    agregarRepuestoAOrden(idOrd, 4, 4);
    cerrarOrden(idOrd, 45.00f, "2026-10-06");

    // Orden #2 (CERRADA - 4 líneas) - Vehículo 2, Mecánico 2
    abrirOrden(2, 2, "2026-10-08", "Servicio mayor de motor y suspension", 128500, idOrd);
    agregarRepuestoAOrden(idOrd, 5, 1);
    agregarRepuestoAOrden(idOrd, 6, 2);
    agregarRepuestoAOrden(idOrd, 7, 1);
    agregarRepuestoAOrden(idOrd, 8, 2);
    cerrarOrden(idOrd, 80.00f, "2026-10-10");

    // Orden #3 (CERRADA - 5 líneas) - Vehículo 3, Mecánico 3
    abrirOrden(3, 3, "2026-10-12", "Revision electrica y afinacion", 30500, idOrd);
    agregarRepuestoAOrden(idOrd, 1, 1);
    agregarRepuestoAOrden(idOrd, 3, 1);
    agregarRepuestoAOrden(idOrd, 9, 2);
    agregarRepuestoAOrden(idOrd, 10, 2);
    agregarRepuestoAOrden(idOrd, 11, 4);
    cerrarOrden(idOrd, 60.00f, "2026-10-13");

    // Orden #4 (CERRADA - 2 líneas) - Vehículo 4, Mecánico 4 (antes de su baja)
    abrirOrden(4, 4, "2026-10-14", "Cambio de filtros y liquido de frenos", 50400, idOrd);
    agregarRepuestoAOrden(idOrd, 2, 1);
    agregarRepuestoAOrden(idOrd, 12, 1);
    cerrarOrden(idOrd, 30.00f, "2026-10-15");

    // Orden #5 (CERRADA - 2 líneas) - Vehículo 5, Mecánico 4 (antes de su baja)
    abrirOrden(5, 4, "2026-10-16", "Revision de bujias y amortiguadores", 20500, idOrd);
    agregarRepuestoAOrden(idOrd, 4, 4);
    agregarRepuestoAOrden(idOrd, 6, 2);
    cerrarOrden(idOrd, 50.00f, "2026-10-17");

    // Damos de baja al Mecánico #4 (ahora tiene 0 órdenes abiertas y 2 cerradas)
    DarDeBajaMecanico(4);

    // Orden #6 (ANULADA - 2 líneas) - Vehículo 6, Mecánico 1
    abrirOrden(6, 1, "2026-10-18", "Presupuesto de frenos y bateria", 65200, idOrd);
    agregarRepuestoAOrden(idOrd, 1, 2);
    agregarRepuestoAOrden(idOrd, 5, 1);
    anularOrden(idOrd);

    // Orden #7 (ANULADA - 1 línea) - Vehículo 7, Mecánico 2
    abrirOrden(7, 2, "2026-10-19", "Cambio de filtro cancelado por cliente", 89300, idOrd);
    agregarRepuestoAOrden(idOrd, 3, 2);
    anularOrden(idOrd);

    // Orden #8 (ABIERTA - 2 líneas) - Vehículo 1, Mecánico 1
    abrirOrden(1, 1, "2026-11-15", "Ruido en correa y luces delanteras", 45100, idOrd);
    agregarRepuestoAOrden(idOrd, 7, 1);
    agregarRepuestoAOrden(idOrd, 9, 2);

    // Orden #9 (ABIERTA - 2 líneas) - Vehículo 2, Mecánico 2
    abrirOrden(2, 2, "2026-11-16", "Vibracion al frenar en carretera", 129100, idOrd);
    agregarRepuestoAOrden(idOrd, 8, 2);
    agregarRepuestoAOrden(idOrd, 10, 1);

    // Orden #10 (ABIERTA - 1 línea) - Vehículo 8, Mecánico 3
    abrirOrden(8, 3, "2026-11-18", "Mantenimiento de los 15.000 km", 15500, idOrd);
    agregarRepuestoAOrden(idOrd, 11, 4);
}

int main () {
    #ifdef _WIN32
        SetConsoleOutputCP(65001);
    #endif
    // 1. Inicializar carpeta datos/ y archivos binarios de entidades
    if (!inicializarArchivosSistema()) {
        uiErrorInicializacionSistema();
        return 1;
    }
    prepoblarDatosIniciales();
    
    // 2. Cargar o crear datos/taller.bin (Sección 1.1)
    Taller datosTaller;
    if (!existeArchivoTaller()) {
        uiConfigurarTallerInicial(datosTaller);
    } else {
        leerTaller(datosTaller);
        uiTallerCargado(datosTaller);
    }

    int mayuya = 0;
    int mayuya2 = 0;
    bool primeraVezPrincipal = true;

    do {
        if (primeraVezPrincipal) {
            limpiar();
            primeraVezPrincipal = false;
        }
        menuPrincipal();

        if (!(cin >> mayuya)){
            if (cin.eof()) {
                mayuya = 0; // Si se acabó el archivo, forzamos la salida limpia
                break;
            }
            cin.clear();
            cin.ignore(10000, '\n');
            mayuya = -1;
        }

        switch (mayuya) {
            case 1: {
                bool primeraVezSub = true;
                do{
                    if (primeraVezSub) {
                        limpiar();
                        primeraVezSub = false;
                    }
                    menuVehículos();
                    
                    if (!(cin >> mayuya2)){
                        if (cin.eof()) {
                            mayuya2 = 0; // Salida limpia si el archivo termina aquí
                            break;
                        }
                        cin.clear();
                        cin.ignore(10000, '\n');
                        mayuya2 = -1;
                    }

                    switch (mayuya2) {
                        case 1: 
                            uiRegistrarVehiculo();
                            pausar();
                            limpiar();
                            break;
                        case 2:
                            uiBuscarVehiculo();
                            pausar();
                            limpiar();
                            break;
                        case 3:
                            uiActualizarVehiculo();
                            pausar();
                            limpiar();
                            break;
                        case 4:
                            uiEliminarVehiculo();
                            pausar();
                            limpiar();
                            break;
                        case 5:
                            uiListarVehiculos();
                            pausar();
                            limpiar();
                            break;
                        case 6:
                            mostrarVehiculoIndividual();
                            pausar();
                            limpiar();
                            break;
                        case 7:
                            mostrarListaVehiculosCompleta();
                            pausar();
                            limpiar();
                            break;
                        case 0:
                            break;
                        default:
                            cin.ignore(10000, '\n');
                            uiOpcionInvalida();
                            pausar();
                            limpiar();
                            break;
                    }
                }while(mayuya2 != 0);
                break;
            }case 2: {
                bool primeraVezSub = true;
                do{
                    if (primeraVezSub) {
                        limpiar();
                        primeraVezSub = false;
                    }
                    menuMecánicos();
                
                    if (!(cin >> mayuya2)){
                        if (cin.eof()) {
                            mayuya2 = 0; // Salida limpia si el archivo termina aquí
                            break;
                        }
                        cin.clear();
                        cin.ignore(10000, '\n');
                        mayuya2 = -1;
                    }

                    switch (mayuya2) {
                        case 1: 
                            uiRegistrarMecanico();
                            pausar();
                            limpiar();
                            break;
                        case 2:
                            uiBuscarMecanicoID();
                            pausar();
                            limpiar();
                            break;
                        case 3:
                            uiListarMecanicos();
                            pausar();
                            limpiar();
                            break;
                        case 4:
                            uiDarDeBajaMecanico();
                            pausar();
                            limpiar();
                            break;
                        case 0:
                            break;  
                        default: 
                            cin.ignore(10000, '\n');
                            uiOpcionInvalida();
                            pausar();
                            limpiar();
                            break;
                    }
                }while(mayuya2 != 0);
                limpiar();
                break;
            
            } case 3: {
                bool primeraVezSub = true;
                do {
                    if (primeraVezSub){
                        limpiar();
                        primeraVezSub = false;
                    }
                    menuRepuestos();

                    if (!(cin >> mayuya2)){
                        if (cin.eof()) {
                            mayuya2 = 0; // Salida limpia si el archivo termina aquí
                            break;
                        }
                        cin.clear();
                        cin.ignore(10000, '\n');
                        mayuya2 = -1;
                    }

                    switch (mayuya2){
                        case 1:
                            uiRegistrarRepuesto();
                            pausar();
                            limpiar();
                            break;
                        case 2:
                            uiBuscarRepuesto();
                            pausar();
                            limpiar();
                            break;
                        case 3:
                            uiEntradaMercancia();
                            pausar();
                            limpiar();
                            break;
                        case 4:
                            uiListarRepuestos();
                            pausar();
                            limpiar();
                            break;
                        case 5:
                            uiCambiarPrecioRepuesto();
                            pausar();
                            limpiar();
                            break;
                        case 6:
                            uiEliminarRepuesto();
                            pausar();
                            limpiar();
                            break;
                        case 0:
                            break;
                        default:
                            cin.ignore(10000, '\n');
                            uiOpcionInvalida();
                            pausar();
                            limpiar();
                            break;
                    }
                } while(mayuya2 != 0);
                limpiar();
                break;
            } case 4: {
                bool primeraVezSub = true;
                do{
                    if (primeraVezSub){
                        limpiar();
                        primeraVezSub = false;
                    }
                    menuÓrdenes();

                    if (!(cin >> mayuya2)){
                        if (cin.eof()) {
                            mayuya2 = 0; // Salida limpia si el archivo termina aquí
                            break;
                        }
                        cin.clear();
                        cin.ignore(10000, '\n');
                        mayuya2 = -1;
                    }
                    
                    switch (mayuya2){
                        case 1:
                            uiAbrirOrden();
                            pausar();
                            limpiar();
                            break; 
                        case 2:
                            uiAgregarRepuestoOrden();
                            pausar();
                            limpiar();
                            break;
                        case 3:
                            uiQuitarRepuestoOrden();
                            pausar();
                            limpiar();
                            break;
                        case 4:
                            uiCerrarOrden();
                            pausar();
                            limpiar();
                            break;
                        case 5:
                            uiAnularOrden();
                            pausar();
                            limpiar();
                            break;
                        case 6:
                            uiVerDetalleOrden();
                            pausar();
                            limpiar();
                            break;
                        case 7:
                            uiListarOrdenes();
                            pausar();
                            limpiar();
                            break;
                        case 0:
                            break;
                        default:
                            cin.ignore(10000, '\n');
                            uiOpcionInvalida();
                            pausar();
                            limpiar();
                            break;
                    }
                }while(mayuya2 != 0);
                break;

            } case 5: {
                bool primeraVezSub = true;
                do {
                    if (primeraVezSub) {
                        limpiar();
                        primeraVezSub = false;
                    }
                    menuReportes();
                    if (!(cin >> mayuya2)) { if (cin.eof()) { mayuya2 = 0; break; } cin.clear(); cin.ignore(10000, '\n'); mayuya2 = -1; }
                    switch (mayuya2) {
                        case 1: {
                            uiReporteHistorialVehiculo();
                            pausar();
                            limpiar();
                            break;
                        }
                        case 2: {
                            cin.ignore(10000, '\n'); 
                            reporteRepuestosMasUtilizados(); 
                            pausar(); 
                            limpiar();
                            break;
                        }
                        case 3: {  
                            cin.ignore(10000, '\n'); 
                            reporteFacturacionPorMecanico(); 
                            pausar(); 
                            limpiar();
                            break;
                        }
                        case 0: break;
                        default:
                            cin.ignore(10000, '\n');
                            uiOpcionInvalida();
                            pausar();
                            limpiar();
                            break;
                    }
                } while (mayuya2 != 0);
                break;
            } case 6: {
                bool primeraVezSub = true;
                do {
                    if (primeraVezSub) {
                        limpiar();
                        primeraVezSub = false;
                    }
                    menuMantenimiento();
                    if (!(cin >> mayuya2)) {
                        if (cin.eof()) {
                            mayuya2 = 0;
                            break;
                        }
                        cin.clear();
                        cin.ignore(10000, '\n');
                        uiOpcionInvalida();
                        pausar();
                        limpiar();
                        continue;
                    }
                    switch (mayuya2) {
                        case 1:
                            cin.ignore(10000, '\n');
                            uiVerificarIntegridad();
                            pausar();
                            limpiar();
                            break;
                        case 2:
                            cin.ignore(10000, '\n');
                            crearBackup();
                            pausar();
                            limpiar();
                            break;
                        case 0:
                            limpiar();
                            break;
                        default:
                            cin.ignore(10000, '\n');
                            uiOpcionInvalida();
                            pausar();
                            limpiar();
                            break;
                    }
                } while (mayuya2 != 0);
                break;
            } case 0: {
                uiMensajeSalida();
                break;
            } default:
                cin.ignore(10000, '\n');
                uiOpcionInvalida();
                pausar();
                limpiar();
            break;
        }
    } while (mayuya != 0);
//miau
//opcion y opcion2 pasaron a llamarse mayuya por el homenaje a tan hermoso ser
return 0;
}