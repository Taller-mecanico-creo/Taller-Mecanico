#ifndef OPERACIONES_MECANICOS_HPP
#define OPERACIONES_MECANICOS_HPP

#include "Mecanico.hpp"
#include "../utilidades/TiposBase.hpp"

namespace tm_v3 {

class OperacionesMecanicos {
public:
    OperacionesMecanicos() = delete;
    OperacionesMecanicos(const OperacionesMecanicos&) = delete;
    OperacionesMecanicos& operator=(const OperacionesMecanicos&) = delete;

    static int contarOrdenesAbiertas(int idMecanico);
    static CodigoResultado buscarPorCedula(const char* cedula, Mecanico& salida);
    static CodigoResultado obtenerPorID(int id, Mecanico& salida, long* posBytesLeida = nullptr);
    static CodigoResultado registrar(Mecanico datos, int& idAsignado);
    static CodigoResultado listar(Mecanico resultados[], int& cantidad, bool& hayMas);
    static CodigoResultado darDeBaja(int id);
};

} // namespace tm_v3

#endif