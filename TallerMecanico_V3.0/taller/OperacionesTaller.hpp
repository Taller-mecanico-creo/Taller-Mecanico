#ifndef OPERACIONES_TALLER_HPP
#define OPERACIONES_TALLER_HPP

#include "Taller.hpp"

namespace tm_v3 {

class OperacionesTaller {
public:
    OperacionesTaller() = delete;
    OperacionesTaller(const OperacionesTaller&) = delete;
    OperacionesTaller& operator=(const OperacionesTaller&) = delete;

    static bool inicializarArchivosSistema();
    static bool existeArchivoTaller();
    static bool guardarTaller(Taller datos);
    static bool leerTaller(Taller& salida);
};

} // namespace tm_v3

#endif