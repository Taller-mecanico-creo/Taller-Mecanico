#ifndef OPERACIONES_REPUESTOS_HPP
#define OPERACIONES_REPUESTOS_HPP

#include "Repuesto.hpp"
#include "../utilidades/TiposBase.hpp"

namespace tm_v3 {

class OperacionesRepuestos {
public:
    OperacionesRepuestos() = delete;
    OperacionesRepuestos(const OperacionesRepuestos&) = delete;
    OperacionesRepuestos& operator=(const OperacionesRepuestos&) = delete;

    static CodigoResultado registrar(Repuesto datos, int& idAsignado);
    static CodigoResultado buscarPorID(int id, Repuesto& salida, long* posBytesLeida = nullptr);
    static CodigoResultado buscarPorCodigo(const char* codigo, Repuesto& salida);
    static CodigoResultado buscarPorNombreParcial(const char* subcadena, Repuesto resultados[], int& cantidad, bool& hayMas);
    static CodigoResultado registrarEntradaMercancia(int idRepuesto, int cantidad, int& nuevoStock);
    static CodigoResultado listarActivos(Repuesto resultados[], int& cantidad, bool& hayMas);
    static CodigoResultado listarBajoStock(Repuesto resultados[], int& cantidad, bool& hayMas);
    static CodigoResultado cambiarPrecio(int idRepuesto, float nuevoPrecio);
    static CodigoResultado eliminar(int idRepuesto);
};

} // namespace tm_v3

#endif