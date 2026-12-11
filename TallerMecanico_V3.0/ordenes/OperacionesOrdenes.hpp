#ifndef OPERACIONES_ORDENES_HPP
#define OPERACIONES_ORDENES_HPP

#include "OrdenServicio.hpp"
#include "../utilidades/TiposBase.hpp"

namespace tm_v3 {

class OperacionesOrdenes {
public:
    OperacionesOrdenes() = delete;
    OperacionesOrdenes(const OperacionesOrdenes&) = delete;
    OperacionesOrdenes& operator=(const OperacionesOrdenes&) = delete;

    static int contarOrdenesAbiertasPorMecanico(int idMecanico);
    static bool tieneOrdenAbiertaVehiculo(int idVehiculo, int& idOrdenConflictiva);
    static bool vehiculoTieneOrdenes(int idVehiculo);
    static bool repuestoUsadoEnOrdenes(int idRepuesto);

    static CodigoResultado abrirOrden(int idVehiculo,
                                      int idMecanico,
                                      const char* fechaApertura,
                                      const char* descripcionFalla,
                                      int kilometrajeIngreso,
                                      int& idOrdenAsignado);

    static CodigoResultado buscarPorID(int idOrden, OrdenServicio& salida, long* posBytesLeida = nullptr);
    static CodigoResultado agregarRepuesto(int idOrden, int idRepuesto, int cantidad);
    static CodigoResultado quitarRepuesto(int idOrden, int idRepuesto);
    static CodigoResultado cerrarOrden(int idOrden, float manoObra, const char* fechaCierre);
    static CodigoResultado anularOrden(int idOrden);

    static float calcularTotal(const OrdenServicio& orden);
    static CodigoResultado listarPorEstado(const char* estadoBuscado,
                                           OrdenServicio resultados[],
                                           int& cantidad,
                                           bool& hayMas);
    static CodigoResultado listarPorVehiculo(int idVehiculo,
                                             OrdenServicio resultados[],
                                             int& cantidad,
                                             bool& hayMas);
    static CodigoResultado listarPorMecanico(int idMecanico,
                                             OrdenServicio resultados[],
                                             int& cantidad,
                                             bool& hayMas);
};

} // namespace tm_v3

#endif