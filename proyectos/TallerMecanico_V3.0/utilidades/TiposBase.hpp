#ifndef TIPOS_BASE_HPP
#define TIPOS_BASE_HPP

#include <type_traits>

namespace tm_v3 {

// Límites y tamaños fijos
constexpr int MAX_DETALLES_ORDEN = 15;
constexpr int MAX_RESULTADOS     = 20;
constexpr int MAX_TOP_REPUESTOS  = 10;

// Rutas por defecto de los archivos binarios
constexpr const char* RUTA_TALLER     = "datos/taller.bin";
constexpr const char* RUTA_VEHICULOS  = "datos/vehiculos.bin";
constexpr const char* RUTA_MECANICOS  = "datos/mecanicos.bin";
constexpr const char* RUTA_REPUESTOS  = "datos/repuestos.bin";
constexpr const char* RUTA_ORDENES    = "datos/ordenes.bin";

// Códigos de resultado uniformes para operaciones
enum class CodigoResultado {
    OK = 0,
    ERROR_ARCHIVO,
    NO_EXISTE,
    ELIMINADO,
    DUPLICADO,
    DATOS_INVALIDOS,
    TIENE_RELACIONES,
    VEHICULO_NO_EXISTE,
    VEHICULO_ELIMINADO,
    MECANICO_NO_EXISTE,
    MECANICO_DE_BAJA,
    REPUESTO_NO_EXISTE,
    REPUESTO_ELIMINADO,
    ORDEN_YA_ABIERTA,
    LIMITE_ORDENES_MECANICO,
    KM_MENOR,
    ORDEN_NO_ABIERTA,
    ORDEN_YA_ANULADA,
    STOCK_INSUFICIENTE,
    LIMITE_DETALLES,
    DETALLE_VACIO_SIN_MANO_OBRA
};

// Cabecera estándar de archivo
struct ArchivoHeader {
    int cantidadRegistros;
    int proximoID;
    int registrosActivos;
    int version;
};

static_assert(sizeof(ArchivoHeader) == 16,
              "ArchivoHeader debe medir exactamente 16 bytes (compatibilidad P2)");
static_assert(std::is_trivially_copyable<ArchivoHeader>::value,
              "ArchivoHeader debe ser trivialmente copiable");

} // namespace tm_v3

#endif