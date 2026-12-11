# Sistema de Gestión de Taller Mecánico — Versión 3.0 (POO)

Migración integral del Sistema de Gestión de Taller Mecánico desde programación estructurada (Proyecto 2) hacia **Programación Orientada a Objetos (POO)** en C++17, manteniendo **compatibilidad binaria del 100%** con los archivos `.bin` generados en la fase anterior.

---

## 1. Estructura de Carpetas y Responsabilidad de cada Módulo

Todo el sistema está encapsulado bajo `namespace tm_v3`:

```text
TallerMecanico_V3.0/
├── main.cpp                         # Inicializa archivos del sistema y delega el control a Interfaz
├── Makefile                         # Compilación separada (.cpp -> .o) e incremental con -Wall -Wextra
├── README_V3.md                     # Documentación técnica, firmas y análisis de diseño
├── utilidades/                      # Clases estáticas no instanciables de validación y formato
│   ├── TiposBase.hpp                # Constantes, rutas, ArchivoHeader (16 B) y enum CodigoResultado
│   ├── Validaciones.hpp / .cpp      # Validación sintáctica (fechas, placas, cédulas, especialidades)
│   └── Formatos.hpp / .cpp          # Formateo de time_t, rutas y comparación insensible a mayúsculas
├── persistencia/                    # Motor genérico de acceso directo binario con templates
│   └── GestorArchivos.hpp           # CRUD genérico y recorrido secuencial en O(1) de memoria
├── taller/                          # Configuración general del taller (taller.bin)
│   ├── Taller.hpp / .cpp
│   └── OperacionesTaller.hpp / .cpp
├── vehiculos/                       # Entidad y lógica de negocio de vehículos (vehiculos.bin)
│   ├── Vehiculo.hpp / .cpp
│   └── OperacionesVehiculos.hpp / .cpp
├── mecanicos/                       # Entidad y lógica de negocio de mecánicos (mecanicos.bin)
│   ├── Mecanico.hpp / .cpp
│   └── OperacionesMecanicos.hpp / .cpp
├── repuestos/                       # Entidad y control de inventario (repuestos.bin)
│   ├── Repuesto.hpp / .cpp
│   └── OperacionesRepuestos.hpp / .cpp
├── ordenes/                         # Órdenes de servicio, detalles y estadísticas (ordenes.bin)
│   ├── DetalleOrden.hpp / .cpp
│   ├── OrdenServicio.hpp / .cpp
│   ├── OperacionesOrdenes.hpp / .cpp
│   └── Reportes.hpp / .cpp
├── interfaz/                        # Única capa con std::cin / std::cout y menús de consola
│   └── Interfaz.hpp / .cpp
├── datos/                           # Archivos binarios (.bin) compatibles con el Proyecto 2
└── pruebas/                         # Entradas, salidas y diff de los casos de uso
```

---

## 2. Compilación y Ejecución

### Requisitos
* Compilador compatible con **C++17** (`g++` 8 o superior / MinGW-w64).
* Herramienta `make` (o `mingw32-make` en Windows).

### Comandos
```bash
# Compilar cada .cpp por separado a .o y enlazar el ejecutable
make

# Ejecutar el sistema
./taller_mecanico.exe

# Eliminar archivos objeto (.o) y ejecutable
make clean
```

---

## 3. Interfaz Mínima Exigida por `GestorArchivos<T>`

Para que `GestorArchivos` pueda persistir, leer, actualizar y eliminar cualquier entidad `T` sin conocer sus atributos internos, exige:

1. **Restricción en tiempo de compilación:** `std::is_trivially_copyable<T>::value == true`.
2. **Métodos requeridos en `T`** (declarados `private` y accesibles para el gestor mediante `friend class GestorArchivos`):

| Método en `T` | Dónde se invoca | Por qué es necesario |
| :--- | :--- | :--- |
| `int getId() const` | `guardar`, `sobrescribir` | Calcular el *offset* físico en disco: `sizeof(ArchivoHeader) + (id - 1) * sizeof(T)`. |
| `void setId(int)` | `guardar` | Asignar el `proximoID` leído desde la cabecera del archivo antes de escribir. |
| `bool isEliminado() const` | `eliminar` | Evitar marcar como eliminado dos veces un registro ya dado de baja lógicamente. |
| `void setEliminado(bool)` | `guardar`, `eliminar` | Inicializar en `false` al crear y marcar en `true` en el borrado lógico. |
| `void setFechaCreacion(std::time_t)` | `guardar` | Registrar la marca de tiempo exacta en que el registro se escribió por primera vez. |
| `void setFechaUltimaModificacion(std::time_t)` | `guardar`, `sobrescribir` | Actualizar la auditoría temporal cada vez que el registro sufre cambios en disco. |

---

## 4. Dónde Viven las Reglas de las Líneas de la Orden y Por Qué

En nuestro diseño del Proyecto 2, las líneas de detalle están embebidas como un arreglo fijo (`DetalleOrden detalles[MAX_DETALLES_ORDEN]`, máximo 15) dentro de cada registro `OrdenServicio` (`464 bytes`), por lo que no requieren un archivo separado.

* **En `OrdenServicio` (reglas internas de la orden):** Vive toda la lógica que depende exclusivamente de la propia orden (`agregarDetalle` acumulando unidades si el `idRepuesto` ya existe y respetando el límite de 15 líneas; `quitarDetalle` compactando el arreglo; `cerrar` validando que exista al menos un repuesto o mano de obra > 0; `anular` y `calcularTotal` sumando mano de obra + subtotales históricos).
* **En `OperacionesOrdenes` (coordinación entre archivos):** Vive la validación y actualización del stock en `repuestos.bin` al agregar o quitar repuestos, la verificación de que el vehículo no tenga otra orden `ABIERTA`, el límite de 5 órdenes abiertas por mecánico y la devolución de inventario al anular una orden `ABIERTA`.

---

## 5. Firmas Públicas de Clases y Módulos de Operaciones

### 5.1 Entidades de Dominio
* **`Taller` (`344 bytes`):**
  * `Taller()`, `Taller(const char* nombre, const char* rif, const char* direccion, const char* telefono)`
  * Getters: `getNombre()`, `getRif()`, `getDireccion()`, `getTelefono()`, `getFechaUltimaModificacion()`
  * Setters: `bool setNombre(...)`, `bool setRif(...)`, `bool setDireccion(...)`, `bool setTelefono(...)`
  * Utilidad: `bool estaCompleto() const`, `static std::size_t tamanioBytes()`
* **`Vehiculo` (`288 bytes`):**
  * `Vehiculo()`, `Vehiculo(const char* placa, const char* marca, const char* modelo, int anio, int kilometraje, const char* nombreProp, const char* cedulaProp, const char* telefonoProp)`
  * Getters: `getId()`, `getPlaca()`, `getMarca()`, `getModelo()`, `getAnio()`, `getKilometraje()`, `getNombrePropietario()`, `getCedulaPropietario()`, `getTelefonoPropietario()`, `isEliminado()`, `getFechaCreacion()`, `getFechaUltimaModificacion()`
  * Setters: `bool setMarca(...)`, `bool setModelo(...)`, `bool setAnio(...)`, `bool setKilometraje(...)`, `bool setNombrePropietario(...)`, `bool setCedulaPropietario(...)`, `bool setTelefonoPropietario(...)`, `bool establecerPlacaNormalizada(...)`
  * Utilidad: `bool estaCompleto() const`, `static std::size_t tamanioBytes()`
* **`Mecanico` (`176 bytes`):**
  * `Mecanico()`, `Mecanico(const char* nombre, const char* cedula, const char* especialidad, const char* fechaIngreso)`
  * Getters: `getId()`, `getNombre()`, `getCedula()`, `getEspecialidad()`, `getFechaIngreso()`, `isEliminado()`, `getFechaCreacion()`, `getFechaUltimaModificacion()`
  * Setters: `bool setNombre(...)`, `bool setCedula(...)`, `bool setEspecialidad(...)`, `bool setFechaIngreso(...)`
  * Utilidad: `bool estaCompleto() const`, `static std::size_t tamanioBytes()`
* **`Repuesto` (`208 bytes`):**
  * `Repuesto()`, `Repuesto(const char* codigo, const char* nombre, const char* marca, float precio, int stock, int stockMinimo)`
  * Getters: `getId()`, `getCodigo()`, `getNombre()`, `getMarca()`, `getPrecio()`, `getStock()`, `getStockMinimo()`, `isEliminado()`, `getFechaCreacion()`, `getFechaUltimaModificacion()`
  * Setters: `bool setCodigo(...)`, `bool setNombre(...)`, `bool setMarca(...)`, `bool setPrecio(...)`, `bool setStock(...)`, `bool setStockMinimo(...)`
  * Utilidad: `bool tieneBajoStock() const`, `bool estaCompleto() const`, `static std::size_t tamanioBytes()`
* **`DetalleOrden` (`12 bytes`) y `OrdenServicio` (`464 bytes`):**
  * `DetalleOrden`: `getIdRepuesto()`, `getCantidad()`, `getPrecioUnitario()`, `getSubtotal()`, `setCantidad(...)`, `setPrecioUnitario(...)`, `estaValido()`, `tamanioBytes()`
  * `OrdenServicio`: `getId()`, `getIdVehiculo()`, `getIdMecanico()`, `getFechaApertura()`, `getFechaCierre()`, `getEstado()`, `getDescripcionFalla()`, `getKilometrajeIngreso()`, `getManoObra()`, `getNumDetalles()`, `getDetalle(int, DetalleOrden&)`, `estaAbierta()`, `estaCerrada()`, `estaAnulada()`, `agregarDetalle(...)`, `quitarDetalle(...)`, `cerrar(...)`, `anular()`, `calcularTotal()`, `estaCompleta()`, `tamanioBytes()`

### 5.2 Módulos de Operaciones y Utilidades
* **`OperacionesTaller`:** `inicializarArchivosSistema()`, `existeArchivoTaller()`, `guardarTaller(Taller)`, `leerTaller(Taller&)`
* **`OperacionesVehiculos`:** `agregar(Vehiculo, int&)`, `buscarPorID(int, Vehiculo&, long*)`, `buscarPorPlaca(const char*, Vehiculo&)`, `buscarPorPropietario(const char*, Vehiculo[], int&, bool&)`, `listarActivos(Vehiculo[], int&, bool&)`, `actualizar(...)`, `eliminar(int)`
* **`OperacionesMecanicos`:** `contarOrdenesAbiertas(int)`, `buscarPorCedula(const char*, Mecanico&)`, `obtenerPorID(int, Mecanico&, long*)`, `registrar(Mecanico, int&)`, `listar(Mecanico[], int&, bool&)`, `darDeBaja(int)`
* **`OperacionesRepuestos`:** `registrar(Repuesto, int&)`, `buscarPorID(int, Repuesto&, long*)`, `buscarPorCodigo(const char*, Repuesto&)`, `buscarPorNombreParcial(const char*, Repuesto[], int&, bool&)`, `registrarEntradaMercancia(int, int, int&)`, `listarActivos(Repuesto[], int&, bool&)`, `listarBajoStock(Repuesto[], int&, bool&)`, `cambiarPrecio(int, float)`, `eliminar(int)`
* **`OperacionesOrdenes`:** `contarOrdenesAbiertasPorMecanico(int)`, `tieneOrdenAbiertaVehiculo(int, int&)`, `vehiculoTieneOrdenes(int)`, `repuestoUsadoEnOrdenes(int)`, `abrirOrden(...)`, `buscarPorID(...)`, `agregarRepuesto(...)`, `quitarRepuesto(...)`, `cerrarOrden(...)`, `anularOrden(...)`, `calcularTotal(...)`, `listarPorEstado(...)`, `listarPorVehiculo(...)`, `listarPorMecanico(...)`
* **`Reportes`:** `ingresosPorRangoFechas(...)`, `topRepuestosMasUsados(...)`, `cargaPorMecanico(...)`, `vehiculosMayorInversion(...)`, `crearRespaldoDatos(...)`, `verificarIntegridadArchivos(...)`
* **`Validaciones` y `Formatos`:** Constructores eliminados (`= delete`); todos sus métodos son `static`.

---

## 6. Verificación de Casos de Uso y Regresión (Caso de Uso 2 y 4)

* **Compatibilidad y Regresión (Casos de Uso 1 y 2):** Al ejecutar el Proyecto 3 con los `.bin` del Proyecto 2 en `datos/` y las entradas de `pruebas/`, el comando `diff` confirma que los datos leídos, cálculos de subtotales y totales de órdenes coinciden exactamente con el Proyecto 2. Las únicas diferencias en consola corresponden a los mensajes de error estandarizados mediante `CodigoResultado` (por ejemplo, mensajes unificados `[ERROR]` en lugar de textos dispersos).
* **Protección de Compatibilidad Binaria (Caso de Uso 4):** Al agregar temporalmente un atributo `std::string campoPrueba;` en `Vehiculo.hpp` y compilar, el compilador detiene la construcción con:
  ```text
  vehiculos/Vehiculo.hpp:69:52: error: static assertion failed:
  Vehiculo debe ser trivialmente copiable para persistencia binaria
  ```
  *(También falla el `static_assert` de tamaño al superar los 288 bytes).*

---

## 7. Preguntas de Análisis

### 1. ¿Por qué los métodos template deben implementarse en el `.hpp`?
En C++, un *template* no es código máquina compilado, sino un molde que el compilador utiliza para generar código concreto solo en el momento en que ve una instanciación (por ejemplo, `GestorArchivos::guardar<Vehiculo>`). Cuando se movió temporalmente `GestorArchivos::guardar` a un `GestorArchivos.cpp` separado y se compiló, cada archivo `.cpp` se tradujo de forma aislada y el enlazador (*linker*) falló con:
```text
undefined reference to `tm_v3::CodigoResultado tm_v3::GestorArchivos::guardar<tm_v3::Vehiculo>(char const*, tm_v3::Vehiculo&, int&)'
```
Al estar la implementación completa en `GestorArchivos.hpp`, cualquier `.cpp` que lo incluya tiene disponible la definición completa para instanciar el tipo `T` que necesite.

### 2. Otros dos cambios que hacen fallar `std::is_trivially_copyable` y qué ocurriría con `read`/`write`
Además de agregar un `std::string`, otros dos cambios en una clase de entidad rompen `std::is_trivially_copyable`:
1. **Declarar un método `virtual` (o heredar de una clase con métodos virtuales):** El compilador inserta un puntero oculto (`vptr`) hacia la tabla de funciones virtuales (`vtable`). Al guardar el objeto con `write` y cargarlo luego con `read` en otra ejecución, ese puntero apunta a direcciones de memoria inválidas del proceso anterior, provocando un fallo de segmentación (*Segmentation Fault*) al invocar cualquier método virtual.
2. **Definir un destructor personalizado no trivial (por ejemplo, `~Vehiculo() {}`) o un constructor de copia personalizado:** El estándar de C++ considera que la clase requiere lógica especial de ciclo de vida y deja de ser trivialmente copiable. Si se permitiera copiar sus bytes con `read`/`write` omitiendo sus constructores/destructores, se corrompería la gestión interna de recursos o invariantes del objeto.

### 3. ¿Por qué la regla "placa única entre los vehículos activos" no puede implementarse en el setter de `Vehiculo` y dónde se ubicó?
Un objeto `Vehiculo` representa únicamente a **un registro aislado en memoria** y no tiene acceso al archivo `vehiculos.bin` ni conocimiento de los demás vehículos registrados (principio de responsabilidad única). Por ello, la validación se dividió en sus tres niveles:
1. `Validaciones::validarPlaca`: verifica que el formato tenga 6 o 7 caracteres alfanuméricos.
2. `Vehiculo::establecerPlacaNormalizada`: valida el formato e impide modificar la placa una vez asignada al vehículo.
3. `OperacionesVehiculos::agregar`: recorre `vehiculos.bin` mediante `GestorArchivos::recorrer<Vehiculo>` para verificar que ningún otro vehículo activo (`!v.isEliminado()`) tenga la misma placa antes de guardar.
