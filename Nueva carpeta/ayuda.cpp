#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <algorithm>

using namespace std;

// ============================================================================
// 1. ESTRUCTURAS DE DATOS (Rol: Arquitecto de Datos)
// ============================================================================

struct Pokemon {
    int id;
    string nombre;
    string tipo1;
    string tipo2;
    int hp;
    int ataque;
    int defensa;
    int sp_atk;
    int sp_def;
    int velocidad;
    int generacion;
    int legendario;

    int sumaEstadisticas() const {
        return hp + ataque + defensa + sp_atk + sp_def + velocidad;
    }
};

// Exactamente en el orden del enunciado, compilador 64 bits, sin #pragma pack
struct Captura {
    int   idCaptura;    // identificador de la captura
    int   idPokemon;    // id del Pokémon según pokedex.csv
    char  apodo[15];    // cadena C, hasta 14 caracteres + '\0'
    short nivel;
    float peso;
    bool  activo;       // false = captura liberada (borrado lógico)
    bool  brillante;
    int   fecha;        // AAAAMMDD
};

// ============================================================================
// 2. FUNCIONES AUXILIARES Y VALIDACIÓN DE TEXTO (Rol: Ingeniero de Texto)
// ============================================================================

// Verifica que una cadena represente estrictamente un número entero (sin letras ni espacios extra)
bool parsearEnteroEstricto(const string& str, int& resultado) {
    if (str.empty()) return false;
    int inicio = 0;
    if (str[0] == '-') {
        if (str.length() == 1) return false;
        inicio = 1;
    }
    for (size_t i = inicio; i < str.length(); i++) {
        if (!isdigit(static_cast<unsigned char>(str[i]))) return false;
    }
    try {
        resultado = stoi(str);
        return true;
    } catch (...) {
        return false;
    }
}

// Divide una línea CSV por comas conservando campos vacíos (ej. al final de la línea)
vector<string> dividirCSV(const string& linea) {
    vector<string> campos;
    string campo;
    for (size_t i = 0; i < linea.length(); i++) {
        if (linea[i] == ',') {
            campos.push_back(campo);
            campo.clear();
        } else if (linea[i] != '\r') { // Ignorar retorno de carro de Windows (\r)
            campo += linea[i];
        }
    }
    campos.push_back(campo);
    return campos;
}

// Busca un Pokémon en el catálogo válido por su ID (retorna puntero o nullptr si es huérfano)
const Pokemon* buscarPokemonPorID(const vector<Pokemon>& catalogo, int idBuscado) {
    for (size_t i = 0; i < catalogo.size(); i++) {
        if (catalogo[i].id == idBuscado) {
            return &catalogo[i];
        }
    }
    return nullptr;
}

bool cargarYValidarCSV(const string& rutaCSV, vector<Pokemon>& catalogo, vector<int>& lineasInvalidas) {
    ifstream archivo(rutaCSV);
    if (!archivo.is_open()) {
        cerr << "Error: No se pudo abrir " << rutaCSV << endl;
        return false;
    }

    catalogo.clear();
    lineasInvalidas.clear();

    string linea;
    int numeroLinea = 0;

    while (getline(archivo, linea)) {
        numeroLinea++;
        // Limpiar posible '\r' al final
        if (!linea.empty() && linea.back() == '\r') {
            linea.pop_back();
        }

        // La línea 1 es el encabezado
        if (numeroLinea == 1) continue;

        // Regla: Una línea vacía es inválida
        if (linea.empty()) {
            lineasInvalidas.push_back(numeroLinea);
            continue;
        }

        vector<string> c = dividirCSV(linea);

        // Regla 01: Tiene exactamente 12 campos
        if (c.size() != 12) {
            lineasInvalidas.push_back(numeroLinea);
            continue;
        }

        Pokemon p;
        int stats[6];
        bool enterosOK = true;

        // Parsear ID, las 6 estadísticas, generación y legendario
        if (!parsearEnteroEstricto(c[0], p.id)) enterosOK = false;
        for (int i = 0; i < 6; i++) {
            if (!parsearEnteroEstricto(c[4 + i], stats[i])) enterosOK = false;
        }
        if (!parsearEnteroEstricto(c[10], p.generacion)) enterosOK = false;
        if (!parsearEnteroEstricto(c[11], p.legendario)) enterosOK = false;

        if (!enterosOK) {
            lineasInvalidas.push_back(numeroLinea);
            continue;
        }

        // Regla 02: id es entero positivo y no se había visto antes en una línea válida
        if (p.id <= 0 || buscarPokemonPorID(catalogo, p.id) != nullptr) {
            lineasInvalidas.push_back(numeroLinea);
            continue;
        }

        // Regla 03: Las seis estadísticas son enteros entre 1 y 255
        bool statsRangoOK = true;
        for (int i = 0; i < 6; i++) {
            if (stats[i] < 1 || stats[i] > 255) statsRangoOK = false;
        }
        if (!statsRangoOK) {
            lineasInvalidas.push_back(numeroLinea);
            continue;
        }

        // Regla 04: generacion entre 1 y 9
        if (p.generacion < 1 || p.generacion > 9) {
            lineasInvalidas.push_back(numeroLinea);
            continue;
        }

        // Regla 05: legendario es 0 o 1
        if (p.legendario != 0 && p.legendario != 1) {
            lineasInvalidas.push_back(numeroLinea);
            continue;
        }

        // Asignar resto de campos y guardar en el catálogo válido
        p.nombre    = c[1];
        p.tipo1     = c[2];
        p.tipo2     = c[3];
        p.hp        = stats[0];
        p.ataque    = stats[1];
        p.defensa   = stats[2];
        p.sp_atk    = stats[3];
        p.sp_def    = stats[4];
        p.velocidad = stats[5];

        catalogo.push_back(p);
    }

    archivo.close();
    return true;
}

// ============================================================================
// 3. RESOLUCIÓN FASE 1: PREGUNTAS T1 A T5
// ============================================================================

void resolverFaseTexto(const vector<Pokemon>& catalogo, const vector<int>& lineasInvalidas,
                       const string& miTipo, int miGeneracion) {
    cout << "\n======================================================\n";
    cout << "                 FASE 1: TEXTO (CSV)                  \n";
    cout << "======================================================\n";

    // --- T1: lineas validas e invalidas ---
    cout << "T1: " << catalogo.size() << " validas; lineas: ";
    for (size_t i = 0; i < lineasInvalidas.size(); i++) {
        cout << lineasInvalidas[i] << (i + 1 < lineasInvalidas.size() ? ", " : "");
    }
    cout << "\n";

    // --- T2 y T4 ---
    int totalMiTipo = 0;
    int unSoloTipo = 0;
    double sumaHP = 0.0;
    vector<Pokemon> filtradosPorTipo;

    for (size_t i = 0; i < catalogo.size(); i++) {
        const Pokemon& p = catalogo[i];
        if (p.tipo1 == miTipo || p.tipo2 == miTipo) {
            totalMiTipo++;
            if (p.tipo2.empty()) {
                unSoloTipo++;
            }
            sumaHP += p.hp;
            filtradosPorTipo.push_back(p);
        }
    }

    cout << "T2: " << totalMiTipo << " / " << unSoloTipo << "\n";

    // --- T3 ---
    const Pokemon* masVeloz = nullptr;
    for (size_t i = 0; i < catalogo.size(); i++) {
        const Pokemon& p = catalogo[i];
        if (p.generacion == miGeneracion) {
            if (masVeloz == nullptr ||
                p.velocidad > masVeloz->velocidad ||
                (p.velocidad == masVeloz->velocidad && p.id < masVeloz->id)) {
                masVeloz = &p;
            }
        }
    }
    if (masVeloz != nullptr) {
        cout << "T3: " << masVeloz->nombre << "\n";
    } else {
        cout << "T3: N/A\n";
    }

    // --- T4 ---
    double promedioHP = (totalMiTipo > 0) ? (sumaHP / totalMiTipo) : 0.0;
    cout << fixed << setprecision(2);
    cout << "T4: " << promedioHP << "\n";

    // --- T5 ---
    // Ordenar por suma de las 6 estadísticas (descendente) y desempate por menor id
    sort(filtradosPorTipo.begin(), filtradosPorTipo.end(), [](const Pokemon& a, const Pokemon& b) {
        int sumaA = a.sumaEstadisticas();
        int sumaB = b.sumaEstadisticas();
        if (sumaA != sumaB) return sumaA > sumaB;
        return a.id < b.id;
    });

    ofstream archivoRanking("ranking.txt");
    int limite = min(static_cast<int>(filtradosPorTipo.size()), 10);
    for (int i = 0; i < limite; i++) {
        archivoRanking << (i + 1) << ","
                       << filtradosPorTipo[i].nombre << ","
                       << filtradosPorTipo[i].sumaEstadisticas() << "\n";
    }
    archivoRanking.close();

    if (limite >= 10) {
        cout << "T5: " << filtradosPorTipo[9].nombre << " / "
             << filtradosPorTipo[0].sumaEstadisticas()
             << "   (Archivo 'ranking.txt' generado)\n";
    } else {
        cout << "T5: Menos de 10 Pokemon para este tipo.\n";
    }
}

// ============================================================================
// 4. RESOLUCIÓN FASES 2 Y 3: BINARIO, ACCESO DIRECTO Y MODIFICACIÓN IN-PLACE
// ============================================================================

// Crea una copia exacta byte a byte del archivo binario original (Regla 3)
bool copiarArchivoBinario(const string& origen, const string& destino) {
    ifstream src(origen, ios::binary);
    ofstream dst(destino, ios::binary | ios::trunc);
    if (!src.is_open() || !dst.is_open()) return false;
    dst << src.rdbuf();
    src.close();
    dst.close();
    return true;
}

void resolverFasesBinario(const string& rutaBinOriginal, const vector<Pokemon>& catalogo,
                          const string& miTipo, int miPosicion) {
    cout << "\n======================================================\n";
    cout << "          FASE 2 Y 3: BINARIO E INTEGRACIÓN           \n";
    cout << "======================================================\n";

    ifstream archivo(rutaBinOriginal, ios::binary);
    if (!archivo.is_open()) {
        cerr << "Error: No se pudo abrir " << rutaBinOriginal << endl;
        return;
    }

    // Medir tamaño total del archivo con seekg y tellg
    archivo.seekg(0, ios::end);
    long tamanoArchivo = archivo.tellg();

    // Volver al inicio para leer el encabezado (cantidad de registros)
    archivo.seekg(0, ios::beg);
    int cantidadRegistros = 0;
    archivo.read(reinterpret_cast<char*>(&cantidadRegistros), sizeof(int));

    // --- B1 ---
    cout << "B1: " << sizeof(Captura) << " / " << tamanoArchivo << " / " << cantidadRegistros << "\n";

    // --- B2 (Acceso directo / random con seekg) ---
    if (miPosicion >= 0 && miPosicion < cantidadRegistros) {
        Captura capPos;
        long offset = sizeof(int) + static_cast<long>(miPosicion) * sizeof(Captura);
        archivo.seekg(offset, ios::beg);
        archivo.read(reinterpret_cast<char*>(&capPos), sizeof(Captura));
        cout << "B2: " << capPos.apodo << " / " << capPos.nivel << "\n";
    } else {
        cout << "B2: Posicion fuera de rango (0.." << (cantidadRegistros - 1) << ")\n";
    }

    // Leer todos los registros para B3 y B4
    archivo.seekg(sizeof(int), ios::beg);
    vector<Captura> capturas(cantidadRegistros);
    archivo.read(reinterpret_cast<char*>(capturas.data()), cantidadRegistros * sizeof(Captura));
    archivo.close();

    // --- B3 y B4 ---
    int activas = 0;
    int brillantesActivas = 0;
    int huerfanasActivas = 0;

    const Captura* mejorCapturaValida = nullptr;
    const Pokemon* pokemonMejorCaptura = nullptr;

    for (int i = 0; i < cantidadRegistros; i++) {
        const Captura& c = capturas[i];
        if (c.activo) {
            activas++;
            if (c.brillante) {
                brillantesActivas++;
            }

            const Pokemon* pk = buscarPokemonPorID(catalogo, c.idPokemon);
            if (pk == nullptr) {
                // Su idPokemon no existe en el catálogo válido -> Huérfana
                huerfanasActivas++;
            } else {
                // No es huérfana: evaluar para B4 (mayor nivel, desempate menor idCaptura)
                if (mejorCapturaValida == nullptr ||
                    c.nivel > mejorCapturaValida->nivel ||
                    (c.nivel == mejorCapturaValida->nivel && c.idCaptura < mejorCapturaValida->idCaptura)) {
                    mejorCapturaValida = &c;
                    pokemonMejorCaptura = pk;
                }
            }
        }
    }

    cout << "B3: " << activas << " / " << brillantesActivas << "\n";

    if (pokemonMejorCaptura != nullptr) {
        cout << "B4: " << pokemonMejorCaptura->nombre << " / " << huerfanasActivas << "\n";
    } else {
        cout << "B4: N/A / " << huerfanasActivas << "\n";
    }

    // --- B5: Modificación in-place sobre una COPIA ---
    string rutaCopia = "capturas_copia.bin";
    if (!copiarArchivoBinario(rutaBinOriginal, rutaCopia)) {
        cerr << "Error al crear la copia del archivo binario.\n";
        return;
    }

    // Abrir la copia con ios::in | ios::out | ios::binary para modificar sin reescribir todo
    fstream archivoCopia(rutaCopia, ios::in | ios::out | ios::binary);
    if (!archivoCopia.is_open()) {
        cerr << "Error al abrir " << rutaCopia << " para modificacion.\n";
        return;
    }

    int cantCopia = 0;
    archivoCopia.read(reinterpret_cast<char*>(&cantCopia), sizeof(int));

    int modificadas = 0;
    for (int i = 0; i < cantCopia; i++) {
        long posRegistro = sizeof(int) + static_cast<long>(i) * sizeof(Captura);

        // Posicionarse y leer registro i
        archivoCopia.seekg(posRegistro, ios::beg);
        Captura reg;
        archivoCopia.read(reinterpret_cast<char*>(&reg), sizeof(Captura));

        if (reg.activo) {
            const Pokemon* pk = buscarPokemonPorID(catalogo, reg.idPokemon);
            // Activa, NO huérfana, de nuestro TIPO (tipo1 o tipo2) y nivel < 50
            if (pk != nullptr && (pk->tipo1 == miTipo || pk->tipo2 == miTipo) && reg.nivel < 50) {
                reg.nivel += 10;
                if (reg.nivel > 100) reg.nivel = 100;

                // Sobrescribir ÚNICAMENTE este registro usando seekp
                archivoCopia.seekp(posRegistro, ios::beg);
                archivoCopia.write(reinterpret_cast<const char*>(&reg), sizeof(Captura));
                modificadas++;
            }
        }
    }

    // Verificar leyendo el archivo resultante para sumar los niveles de todas las activas
    archivoCopia.seekg(sizeof(int), ios::beg);
    long sumaNivelesActivas = 0;
    for (int i = 0; i < cantCopia; i++) {
        Captura regVerif;
        archivoCopia.read(reinterpret_cast<char*>(&regVerif), sizeof(Captura));
        if (regVerif.activo) {
            sumaNivelesActivas += regVerif.nivel;
        }
    }
    archivoCopia.close();

    cout << "B5: " << modificadas << " / " << sumaNivelesActivas
         << "   (Modificado in-place en '" << rutaCopia << "')\n";
}

// ============================================================================
// 5. PROGRAMA PRINCIPAL INTERACTIVO
// ============================================================================

int main() {
    cout << "======================================================\n";
    cout << "       OPERACION POKEDEX - SISTEMA DEL EQUIPO         \n";
    cout << "======================================================\n";

    // Parámetros de TARJETA.txt (puedes cambiarlos aquí o ingresarlos por consola)
    string miTipo;
    int miGeneracion;
    int miPosicion;

    cout << "Ingrese su TIPO (ej. Fuego, Agua, Planta, Electrico, Psiquico, Dragon): ";
    getline(cin, miTipo);
    cout << "Ingrese su GENERACION (1-9): ";
    cin >> miGeneracion;
    cout << "Ingrese su POSICION (0-463): ";
    cin >> miPosicion;

    vector<Pokemon> catalogoValido;
    vector<int> lineasInvalidas;

    if (cargarYValidarCSV("pokedex.csv", catalogoValido, lineasInvalidas)) {
        resolverFaseTexto(catalogoValido, lineasInvalidas, miTipo, miGeneracion);
        resolverFasesBinario("capturas.bin", catalogoValido, miTipo, miPosicion);
    }

    return 0;
}