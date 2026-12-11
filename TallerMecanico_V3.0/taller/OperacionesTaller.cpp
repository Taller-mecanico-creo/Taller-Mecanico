#include "OperacionesTaller.hpp"
#include "../persistencia/GestorArchivos.hpp"
#include "../utilidades/TiposBase.hpp"
#include <ctime>
#include <fstream>

namespace tm_v3 {

CodigoResultado OperacionesTaller::cargar(Taller& salida) {
    std::ifstream archivo(RUTA_TALLER, std::ios::binary);
    if (!archivo.is_open()) {
        return CodigoResultado::NO_EXISTE;
    }

    archivo.seekg(0, std::ios::end);
    if (archivo.tellg() < static_cast<std::streampos>(sizeof(Taller))) {
        archivo.close();
        return CodigoResultado::ERROR_ARCHIVO;
    }

    archivo.seekg(0, std::ios::beg);
    archivo.read(reinterpret_cast<char*>(&salida), sizeof(Taller));
    bool ok = archivo.good();
    archivo.close();

    return ok ? CodigoResultado::OK : CodigoResultado::ERROR_ARCHIVO;
}

CodigoResultado OperacionesTaller::guardar(const Taller& datos) {
    if (!datos.estaCompleto()) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    GestorArchivos::crearDirectorio("datos");

    Taller copia = datos;
    copia.setFechaUltimaModificacion(std::time(nullptr));

    std::ofstream archivo(RUTA_TALLER, std::ios::binary | std::ios::out | std::ios::trunc);
    if (!archivo.is_open()) {
        return CodigoResultado::ERROR_ARCHIVO;
    }

    archivo.write(reinterpret_cast<const char*>(&copia), sizeof(Taller));
    bool ok = archivo.good();
    archivo.close();

    return ok ? CodigoResultado::OK : CodigoResultado::ERROR_ARCHIVO;
}

} // namespace tm_v3