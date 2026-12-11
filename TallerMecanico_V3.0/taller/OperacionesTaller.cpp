#include "OperacionesTaller.hpp"
#include "../persistencia/GestorArchivos.hpp"
#include "../utilidades/Validaciones.hpp"
#include <cstring>
#include <fstream>

namespace tm_v3 {

namespace {
bool tallerValido(const Taller& t) {
    if (!Validaciones::textoNoVacio(t.getNombre()))    return false;
    if (!Validaciones::validarRif(t.getRif()))         return false;
    if (!Validaciones::textoNoVacio(t.getDireccion())) return false;
    if (!Validaciones::textoNoVacio(t.getTelefono()))  return false;
    return true;
}
} // namespace

CodigoResultado OperacionesTaller::cargar(Taller& salida) {
    std::ifstream archivo(RUTA_TALLER, std::ios::binary);
    if (!archivo.is_open()) {
        return CodigoResultado::NO_EXISTE;
    }

    Taller temp;
    archivo.read(reinterpret_cast<char*>(&temp), sizeof(Taller));
    bool lecturaOk = archivo.good() ||
                     (archivo.eof() && archivo.gcount() == static_cast<std::streamsize>(sizeof(Taller)));
    archivo.close();

    if (!lecturaOk) {
        return CodigoResultado::ERROR_ARCHIVO;
    }
    if (!tallerValido(temp)) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    salida = temp;
    return CodigoResultado::OK;
}

CodigoResultado OperacionesTaller::guardar(const Taller& datos) {
    if (!tallerValido(datos)) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    GestorArchivos::crearDirectorio(CARPETA_DATOS);

    std::ofstream archivo(RUTA_TALLER, std::ios::binary | std::ios::trunc);
    if (!archivo.is_open()) {
        return CodigoResultado::ERROR_ARCHIVO;
    }

    archivo.write(reinterpret_cast<const char*>(&datos), sizeof(Taller));
    bool escrituraOk = archivo.good();
    archivo.close();

    return escrituraOk ? CodigoResultado::OK : CodigoResultado::ERROR_ARCHIVO;
}

} // namespace tm_v3