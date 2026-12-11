#ifndef OPERACIONES_TALLER_HPP
#define OPERACIONES_TALLER_HPP

#include "Taller.hpp"
#include "../utilidades/TiposBase.hpp"

namespace tm_v3 {

class OperacionesTaller {
public:
    OperacionesTaller() = delete;
    OperacionesTaller(const OperacionesTaller&) = delete;
    OperacionesTaller& operator=(const OperacionesTaller&) = delete;

    static CodigoResultado cargar(Taller& salida);
    static CodigoResultado guardar(const Taller& datos);
};

} // namespace tm_v3

#endif