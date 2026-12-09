#ifndef TIPOS_BASE_HPP
#define TIPOS_BASE_HPP

#include <cstdint>

namespace tm_v3 {

// Límites y tamaños fijos
constexpr int MAX_DETALLES_ORDEN = 10;
constexpr int MAX_RESULTADOS     = 200;
constexpr int MAX_TOP_REPUESTOS  = 20;

// Rutas por defecto de los archivos binarios
constexpr const char* RUTA_TALLER     = "datos/taller.bin";
constexpr const char* RUTA_VEHICULOS  = "datos/vehiculos.bin";
constexpr const char* RUTA_MECANICOS  = "datos/mecanicos.bin";
constexpr const char* RUTA_REPUESTOS  = "datos/repuestos.bin";
constexpr const char* RUTA_ORDENES    = "datos/ordenes.bin";

// Códigos de resultado uniformes para operaciones
enum class CodigoResultado {
    OK = 0,
    ERROR_APERTURA_ARCHIVO,
    ERROR_LECTURA,
    ERROR_ESCRITURA,
    ERROR_VALIDACION,
    ERROR_NO_ENCONTRADO,
    ERROR_CAPACIDAD_LLENA,
    ERROR_DUPLICADO
};

// Cabecera opcional o estándar de archivo
struct ArchivoHeader {
    char magic[4];
    std::uint32_t version;
    std::uint32_t cantidadRegistros;
};

} // namespace tm_v3

#endif