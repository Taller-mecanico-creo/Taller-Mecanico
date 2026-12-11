#include "OperacionesTaller.hpp"
#include "../persistencia/GestorArchivos.hpp"
#include "../utilidades/TiposBase.hpp"
#include <ctime>
#include <fstream>

namespace tm_v3 {

bool OperacionesTaller::inicializarArchivosSistema() {
    GestorArchivos::crearDirectorio("datos");

    bool okVeh = GestorArchivos::inicializarArchivo(RUTA_VEHICULOS);
    bool okMec = GestorArchivos::inicializarArchivo(RUTA_MECANICOS);
    bool okRep = GestorArchivos::inicializarArchivo(RUTA_REPUESTOS);
    bool okOrd = GestorArchivos::inicializarArchivo(RUTA_ORDENES);

    return okVeh && okMec && okRep && okOrd;
}

bool OperacionesTaller::existeArchivoTaller() {
    std::ifstream archivo(RUTA_TALLER, std::ios::binary);
    if (!archivo.is_open()) return false;

    archivo.seekg(0, std::ios::end);
    std::streampos tam = archivo.tellg();
    archivo.close();

    return tam >= static_cast<std::streampos>(sizeof(Taller));
}

bool OperacionesTaller::guardarTaller(Taller datos) {
    if (!datos.estaCompleto()) return false;

    datos.setFechaUltimaModificacion(std::time(nullptr));

    std::ofstream archivo(RUTA_TALLER, std::ios::binary | std::ios::out | std::ios::trunc);
    if (!archivo.is_open()) return false;

    archivo.write(reinterpret_cast<const char*>(&datos), sizeof(Taller));
    bool ok = archivo.good();
    archivo.close();

    return ok;
}

bool OperacionesTaller::leerTaller(Taller& salida) {
    std::ifstream archivo(RUTA_TALLER, std::ios::binary);
    if (!archivo.is_open()) return false;

    archivo.seekg(0, std::ios::beg);
    archivo.read(reinterpret_cast<char*>(&salida), sizeof(Taller));
    bool ok = archivo.good();
    archivo.close();

    return ok;
}

} // namespace tm_v3