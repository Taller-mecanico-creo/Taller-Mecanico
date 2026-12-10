#include "OrdenServicio.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"

namespace tm_v3 {

OrdenServicio::OrdenServicio()
    : id(0),
      idVehiculo(0),
      idMecanico(0),
      kilometrajeIngreso(0),
      manoObra(0.0f),
      numDetalles(0),
      eliminado(false),
      fechaCreacion(0),
      fechaUltimaModificacion(0) {
    fechaApertura[0]    = '\0';
    fechaCierre[0]      = '\0';
    estado[0]           = '\0';
    descripcionFalla[0] = '\0';
    for (int i = 0; i < MAX_DETALLES_ORDEN; ++i) {
        detalles[i] = DetalleOrden();
    }
}

OrdenServicio::OrdenServicio(int pIdVehiculo, int pIdMecanico, const char* pFechaApertura,
                             const char* pDescripcionFalla, int pKilometrajeIngreso)
    : OrdenServicio() {
    setIdVehiculo(pIdVehiculo);
    setIdMecanico(pIdMecanico);
    setFechaApertura(pFechaApertura);
    setDescripcionFalla(pDescripcionFalla);
    setKilometrajeIngreso(pKilometrajeIngreso);
    Formatos::copiarCadenaSegura(estado, sizeof(estado), "ABIERTA");
}

void OrdenServicio::setId(int nuevoId) { id = nuevoId; }
void OrdenServicio::setEliminado(bool estadoElim) { eliminado = estadoElim; }
void OrdenServicio::setFechaCreacion(std::time_t fecha) { fechaCreacion = fecha; }
void OrdenServicio::setFechaUltimaModificacion(std::time_t fecha) { fechaUltimaModificacion = fecha; }

bool OrdenServicio::setIdVehiculo(int nuevoIdVehiculo) {
    if (nuevoIdVehiculo <= 0) return false;
    idVehiculo = nuevoIdVehiculo;
    return true;
}

bool OrdenServicio::setIdMecanico(int nuevoIdMecanico) {
    if (nuevoIdMecanico <= 0) return false;
    idMecanico = nuevoIdMecanico;
    return true;
}

bool OrdenServicio::setFechaApertura(const char* fecha) {
    if (!Validaciones::validarFecha(fecha)) return false;
    Formatos::copiarCadenaSegura(fechaApertura, sizeof(fechaApertura), fecha);
    return true;
}

bool OrdenServicio::setDescripcionFalla(const char* descripcion) {
    if (!Validaciones::textoNoVacio(descripcion)) return false;
    Formatos::copiarCadenaSegura(descripcionFalla, sizeof(descripcionFalla), descripcion);
    return true;
}

bool OrdenServicio::setKilometrajeIngreso(int km) {
    if (km < 0) return false;
    kilometrajeIngreso = km;
    return true;
}

bool OrdenServicio::setEstado(const char* nuevoEstado) {
    if (!Validaciones::validarEstadoOrden(nuevoEstado)) return false;
    Formatos::copiarCadenaSegura(estado, sizeof(estado), nuevoEstado);
    return true;
}

int OrdenServicio::getId() const { return id; }
int OrdenServicio::getIdVehiculo() const { return idVehiculo; }
int OrdenServicio::getIdMecanico() const { return idMecanico; }
const char* OrdenServicio::getFechaApertura() const { return fechaApertura; }
const char* OrdenServicio::getFechaCierre() const { return fechaCierre; }
const char* OrdenServicio::getEstado() const { return estado; }
const char* OrdenServicio::getDescripcionFalla() const { return descripcionFalla; }
int OrdenServicio::getKilometrajeIngreso() const { return kilometrajeIngreso; }
float OrdenServicio::getManoObra() const { return manoObra; }
int OrdenServicio::getNumDetalles() const { return numDetalles; }

bool OrdenServicio::getDetalle(int indice, DetalleOrden& salida) const {
    if (indice < 0 || indice >= numDetalles) return false;
    salida = detalles[indice];
    return true;
}

bool OrdenServicio::isEliminado() const { return eliminado; }
std::time_t OrdenServicio::getFechaCreacion() const { return fechaCreacion; }
std::time_t OrdenServicio::getFechaUltimaModificacion() const { return fechaUltimaModificacion; }

bool OrdenServicio::estaAbierta() const {
    return Formatos::compararCadenasExactas(estado, "ABIERTA");
}

bool OrdenServicio::estaCerrada() const {
    return Formatos::compararCadenasExactas(estado, "CERRADA");
}

bool OrdenServicio::estaAnulada() const {
    return Formatos::compararCadenasExactas(estado, "ANULADA");
}

CodigoResultado OrdenServicio::agregarDetalle(int idRepuesto, int cantidad, float precioUnitario) {
    if (!estaAbierta()) return CodigoResultado::ORDEN_NO_ABIERTA;
    if (idRepuesto <= 0 || cantidad <= 0 || precioUnitario <= 0.0f) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    for (int i = 0; i < numDetalles; ++i) {
        if (detalles[i].getIdRepuesto() == idRepuesto) {
            int nuevaCant = detalles[i].getCantidad() + cantidad;
            return detalles[i].setCantidad(nuevaCant)
                       ? CodigoResultado::OK
                       : CodigoResultado::DATOS_INVALIDOS;
        }
    }

    if (numDetalles >= MAX_DETALLES_ORDEN) {
        return CodigoResultado::LIMITE_DETALLES;
    }

    detalles[numDetalles] = DetalleOrden(idRepuesto, cantidad, precioUnitario);
    ++numDetalles;
    return CodigoResultado::OK;
}

CodigoResultado OrdenServicio::quitarDetalle(int idRepuesto, int& cantidadDevuelta) {
    cantidadDevuelta = 0;
    if (!estaAbierta()) return CodigoResultado::ORDEN_NO_ABIERTA;
    if (idRepuesto <= 0) return CodigoResultado::DATOS_INVALIDOS;

    int pos = -1;
    for (int i = 0; i < numDetalles; ++i) {
        if (detalles[i].getIdRepuesto() == idRepuesto) {
            pos = i;
            break;
        }
    }

    if (pos == -1) return CodigoResultado::REPUESTO_NO_EXISTE;

    cantidadDevuelta = detalles[pos].getCantidad();
    for (int i = pos; i < numDetalles - 1; ++i) {
        detalles[i] = detalles[i + 1];
    }
    --numDetalles;
    detalles[numDetalles] = DetalleOrden();
    return CodigoResultado::OK;
}

CodigoResultado OrdenServicio::cerrar(float nuevoManoObra, const char* fecha) {
    if (!estaAbierta()) return CodigoResultado::ORDEN_NO_ABIERTA;
    if (nuevoManoObra < 0.0f || !Validaciones::validarFecha(fecha)) {
        return CodigoResultado::DATOS_INVALIDOS;
    }
    if (numDetalles == 0 && nuevoManoObra <= 0.0f) {
        return CodigoResultado::DETALLE_VACIO_SIN_MANO_OBRA;
    }

    manoObra = nuevoManoObra;
    Formatos::copiarCadenaSegura(fechaCierre, sizeof(fechaCierre), fecha);
    Formatos::copiarCadenaSegura(estado, sizeof(estado), "CERRADA");
    return CodigoResultado::OK;
}

CodigoResultado OrdenServicio::anular() {
    if (estaAnulada()) return CodigoResultado::ORDEN_YA_ANULADA;
    Formatos::copiarCadenaSegura(estado, sizeof(estado), "ANULADA");
    return CodigoResultado::OK;
}

float OrdenServicio::calcularTotal() const {
    float totalRepuestos = 0.0f;
    for (int i = 0; i < numDetalles; ++i) {
        totalRepuestos += detalles[i].getSubtotal();
    }
    return manoObra + totalRepuestos;
}

bool OrdenServicio::estaCompleta() const {
    return idVehiculo > 0 &&
           idMecanico > 0 &&
           Validaciones::validarFecha(fechaApertura) &&
           Validaciones::textoNoVacio(descripcionFalla) &&
           kilometrajeIngreso >= 0 &&
           Validaciones::validarEstadoOrden(estado);
}

std::size_t OrdenServicio::tamanioBytes() {
    return sizeof(OrdenServicio);
}

} // namespace tm_v3