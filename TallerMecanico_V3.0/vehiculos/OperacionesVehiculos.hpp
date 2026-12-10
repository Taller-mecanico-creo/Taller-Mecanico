#ifndef OPERACIONES_VEHICULOS_HPP
#define OPERACIONES_VEHICULOS_HPP

#include "Vehiculo.hpp"
#include "../utilidades/TiposBase.hpp"

namespace tm_v3 {

class OperacionesVehiculos {
public:
    OperacionesVehiculos() = delete;
    OperacionesVehiculos(const OperacionesVehiculos&) = delete;
    OperacionesVehiculos& operator=(const OperacionesVehiculos&) = delete;

    static CodigoResultado agregar(Vehiculo datos, int& idAsignado);
    static CodigoResultado buscarPorID(int id, Vehiculo& salida, long* posBytesLeida = nullptr);
    static CodigoResultado buscarPorPlaca(const char* placa, Vehiculo& salida);
    static CodigoResultado buscarPorPropietario(const char* subcadena, Vehiculo resultados[], int& cantidad, bool& hayMas);
    static CodigoResultado listarActivos(Vehiculo resultados[], int& cantidad, bool& hayMas);
    static CodigoResultado actualizar(int id, const char* marca, const char* modelo, int anio,
                                      const char* nombreProp, const char* cedulaProp, const char* telefonoProp);
    static CodigoResultado eliminar(int id);
};

} // namespace tm_v3

#endif