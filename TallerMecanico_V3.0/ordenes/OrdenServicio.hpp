#ifndef ORDEN_SERVICIO_HPP
#define ORDEN_SERVICIO_HPP

#include <cstddef>
#include <ctime>
#include <type_traits>
#include "DetalleOrden.hpp"
#include "../utilidades/TiposBase.hpp"

namespace tm_v3 {

class GestorArchivos;
class OperacionesOrdenes;

class OrdenServicio {
private:
    int id;
    int idVehiculo;
    int idMecanico;
    char fechaApertura[11];
    char fechaCierre[11];
    char estado[12];
    char descripcionFalla[200];
    int kilometrajeIngreso;
    float manoObra;
    DetalleOrden detalles[MAX_DETALLES_ORDEN];
    int numDetalles;

    bool eliminado;
    std::time_t fechaCreacion;
    std::time_t fechaUltimaModificacion;

    friend class GestorArchivos;
    friend class OperacionesOrdenes;

    void setId(int nuevoId);
    void setEliminado(bool estado);
    void setFechaCreacion(std::time_t fecha);
    void setFechaUltimaModificacion(std::time_t fecha);

    bool setIdVehiculo(int nuevoIdVehiculo);
    bool setIdMecanico(int nuevoIdMecanico);
    bool setFechaApertura(const char* fecha);
    bool setDescripcionFalla(const char* descripcion);
    bool setKilometrajeIngreso(int km);
    bool setEstado(const char* nuevoEstado);

public:
    OrdenServicio();
    OrdenServicio(int idVehiculo, int idMecanico, const char* fechaApertura,
                  const char* descripcionFalla, int kilometrajeIngreso);

    int getId() const;
    int getIdVehiculo() const;
    int getIdMecanico() const;
    const char* getFechaApertura() const;
    const char* getFechaCierre() const;
    const char* getEstado() const;
    const char* getDescripcionFalla() const;
    int getKilometrajeIngreso() const;
    float getManoObra() const;
    int getNumDetalles() const;
    bool getDetalle(int indice, DetalleOrden& salida) const;
    bool isEliminado() const;
    std::time_t getFechaCreacion() const;
    std::time_t getFechaUltimaModificacion() const;

    bool estaAbierta() const;
    bool estaCerrada() const;
    bool estaAnulada() const;

    // Reglas de líneas de detalle y cierre (Sección 3.3)
    CodigoResultado agregarDetalle(int idRepuesto, int cantidad, float precioUnitario);
    CodigoResultado quitarDetalle(int idRepuesto, int& cantidadDevuelta);
    CodigoResultado cerrar(float nuevoManoObra, const char* fecha);
    CodigoResultado anular();
    float calcularTotal() const;

    bool estaCompleta() const;
    static std::size_t tamanioBytes();
};

static_assert(sizeof(OrdenServicio) == 464,
              "El tamanio de OrdenServicio debe coincidir exactamente con el struct del Proyecto 2");
static_assert(std::is_trivially_copyable<OrdenServicio>::value,
              "OrdenServicio debe ser trivialmente copiable para persistencia binaria");

} // namespace tm_v3

#endif