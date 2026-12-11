#include "OperacionesOrdenes.hpp"
#include "../persistencia/GestorArchivos.hpp"
#include "../vehiculos/Vehiculo.hpp"
#include "../mecanicos/Mecanico.hpp"
#include "../repuestos/Repuesto.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"

namespace tm_v3 {

int OperacionesOrdenes::contarOrdenesAbiertasPorMecanico(int idMecanico) {
    if (idMecanico <= 0) return 0;

    int contador = 0;
    GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && o.getIdMecanico() == idMecanico && o.estaAbierta()) {
            ++contador;
        }
        return true;
    });
    return contador;
}

bool OperacionesOrdenes::tieneOrdenAbiertaVehiculo(int idVehiculo, int& idOrdenConflictiva) {
    idOrdenConflictiva = 0;
    if (idVehiculo <= 0) return false;

    bool abiertaEncontrada = false;
    GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && o.getIdVehiculo() == idVehiculo && o.estaAbierta()) {
            idOrdenConflictiva = o.getId();
            abiertaEncontrada = true;
            return false;
        }
        return true;
    });
    return abiertaEncontrada;
}

bool OperacionesOrdenes::vehiculoTieneOrdenes(int idVehiculo) {
    if (idVehiculo <= 0) return false;

    bool tiene = false;
    GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && o.getIdVehiculo() == idVehiculo) {
            tiene = true;
            return false;
        }
        return true;
    });
    return tiene;
}

bool OperacionesOrdenes::repuestoUsadoEnOrdenes(int idRepuesto) {
    if (idRepuesto <= 0) return false;

    bool usado = false;
    GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado()) {
            DetalleOrden det;
            for (int i = 0; i < o.getNumDetalles(); ++i) {
                if (o.getDetalle(i, det) && det.getIdRepuesto() == idRepuesto) {
                    usado = true;
                    return false;
                }
            }
        }
        return true;
    });
    return usado;
}

CodigoResultado OperacionesOrdenes::abrirOrden(int idVehiculo,
                                               int idMecanico,
                                               const char* fechaApertura,
                                               const char* descripcionFalla,
                                               int kilometrajeIngreso,
                                               int& idOrdenAsignado) {
    idOrdenAsignado = 0;

    if (!Validaciones::validarFecha(fechaApertura) ||
        !Validaciones::textoNoVacio(descripcionFalla) ||
        kilometrajeIngreso < 0) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    Vehiculo vehiculo;
    CodigoResultado resV = GestorArchivos::leerPorID<Vehiculo>(RUTA_VEHICULOS, idVehiculo, vehiculo);
    if (resV == CodigoResultado::NO_EXISTE || resV == CodigoResultado::ERROR_ARCHIVO) {
        return CodigoResultado::VEHICULO_NO_EXISTE;
    }
    if (vehiculo.isEliminado()) {
        return CodigoResultado::VEHICULO_ELIMINADO;
    }

    Mecanico mecanico;
    CodigoResultado resM = GestorArchivos::leerPorID<Mecanico>(RUTA_MECANICOS, idMecanico, mecanico);
    if (resM == CodigoResultado::NO_EXISTE || resM == CodigoResultado::ERROR_ARCHIVO) {
        return CodigoResultado::MECANICO_NO_EXISTE;
    }
    if (mecanico.isEliminado()) {
        return CodigoResultado::MECANICO_DE_BAJA;
    }

    int idConflicto = 0;
    if (tieneOrdenAbiertaVehiculo(idVehiculo, idConflicto)) {
        return CodigoResultado::ORDEN_YA_ABIERTA;
    }

    if (contarOrdenesAbiertasPorMecanico(idMecanico) >= 5) {
        return CodigoResultado::LIMITE_ORDENES_MECANICO;
    }

    if (kilometrajeIngreso < vehiculo.getKilometraje()) {
        return CodigoResultado::KM_MENOR;
    }

    OrdenServicio nueva(idVehiculo, idMecanico, fechaApertura, descripcionFalla, kilometrajeIngreso);
    if (!nueva.estaCompleta()) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    CodigoResultado resGuardar = GestorArchivos::guardar<OrdenServicio>(RUTA_ORDENES, nueva, idOrdenAsignado);
    if (resGuardar != CodigoResultado::OK) {
        return resGuardar;
    }

    vehiculo.setKilometraje(kilometrajeIngreso);
    return GestorArchivos::sobrescribir<Vehiculo>(RUTA_VEHICULOS, vehiculo);
}

CodigoResultado OperacionesOrdenes::buscarPorID(int idOrden, OrdenServicio& salida, long* posBytesLeida) {
    CodigoResultado res = GestorArchivos::leerPorID<OrdenServicio>(RUTA_ORDENES, idOrden, salida, posBytesLeida);
    if (res != CodigoResultado::OK) return res;
    if (salida.isEliminado()) return CodigoResultado::ELIMINADO;
    return CodigoResultado::OK;
}

CodigoResultado OperacionesOrdenes::agregarRepuesto(int idOrden, int idRepuesto, int cantidad) {
    if (idOrden <= 0 || idRepuesto <= 0 || cantidad <= 0) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    OrdenServicio orden;
    CodigoResultado resO = buscarPorID(idOrden, orden);
    if (resO != CodigoResultado::OK) return resO;
    if (!orden.estaAbierta()) return CodigoResultado::ORDEN_NO_ABIERTA;

    Repuesto repuesto;
    CodigoResultado resR = GestorArchivos::leerPorID<Repuesto>(RUTA_REPUESTOS, idRepuesto, repuesto);
    if (resR == CodigoResultado::NO_EXISTE || resR == CodigoResultado::ERROR_ARCHIVO) {
        return CodigoResultado::REPUESTO_NO_EXISTE;
    }
    if (repuesto.isEliminado()) {
        return CodigoResultado::REPUESTO_ELIMINADO;
    }
    if (repuesto.getStock() < cantidad) {
        return CodigoResultado::STOCK_INSUFICIENTE;
    }

    OrdenServicio copiaOrden = orden;
    CodigoResultado resDet = copiaOrden.agregarDetalle(idRepuesto, cantidad, repuesto.getPrecio());
    if (resDet != CodigoResultado::OK) return resDet;

    int nuevoStock = repuesto.getStock() - cantidad;
    if (!repuesto.setStock(nuevoStock)) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    CodigoResultado resRep = GestorArchivos::sobrescribir<Repuesto>(RUTA_REPUESTOS, repuesto);
    if (resRep != CodigoResultado::OK) return resRep;

    CodigoResultado resOrd = GestorArchivos::sobrescribir<OrdenServicio>(RUTA_ORDENES, copiaOrden);
    if (resOrd != CodigoResultado::OK) {
        repuesto.setStock(nuevoStock + cantidad);
        GestorArchivos::sobrescribir<Repuesto>(RUTA_REPUESTOS, repuesto);
        return resOrd;
    }

    return CodigoResultado::OK;
}

CodigoResultado OperacionesOrdenes::quitarRepuesto(int idOrden, int idRepuesto) {
    if (idOrden <= 0 || idRepuesto <= 0) return CodigoResultado::DATOS_INVALIDOS;

    OrdenServicio orden;
    CodigoResultado resO = buscarPorID(idOrden, orden);
    if (resO != CodigoResultado::OK) return resO;
    if (!orden.estaAbierta()) return CodigoResultado::ORDEN_NO_ABIERTA;

    int cantidadDevuelta = 0;
    OrdenServicio copiaOrden = orden;
    CodigoResultado resDet = copiaOrden.quitarDetalle(idRepuesto, cantidadDevuelta);
    if (resDet != CodigoResultado::OK) return resDet;

    Repuesto repuesto;
    CodigoResultado resR = GestorArchivos::leerPorID<Repuesto>(RUTA_REPUESTOS, idRepuesto, repuesto);
    if (resR != CodigoResultado::OK) return resR;

    int stockOriginal = repuesto.getStock();
    if (!repuesto.setStock(stockOriginal + cantidadDevuelta)) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    CodigoResultado resRep = GestorArchivos::sobrescribir<Repuesto>(RUTA_REPUESTOS, repuesto);
    if (resRep != CodigoResultado::OK) return resRep;

    CodigoResultado resOrd = GestorArchivos::sobrescribir<OrdenServicio>(RUTA_ORDENES, copiaOrden);
    if (resOrd != CodigoResultado::OK) {
        repuesto.setStock(stockOriginal);
        GestorArchivos::sobrescribir<Repuesto>(RUTA_REPUESTOS, repuesto);
        return resOrd;
    }

    return CodigoResultado::OK;
}

CodigoResultado OperacionesOrdenes::cerrarOrden(int idOrden, float manoObra, const char* fechaCierre) {
    if (idOrden <= 0) return CodigoResultado::DATOS_INVALIDOS;

    OrdenServicio orden;
    CodigoResultado resO = buscarPorID(idOrden, orden);
    if (resO != CodigoResultado::OK) return resO;

    CodigoResultado resCerrar = orden.cerrar(manoObra, fechaCierre);
    if (resCerrar != CodigoResultado::OK) return resCerrar;

    return GestorArchivos::sobrescribir<OrdenServicio>(RUTA_ORDENES, orden);
}

CodigoResultado OperacionesOrdenes::anularOrden(int idOrden) {
    if (idOrden <= 0) return CodigoResultado::DATOS_INVALIDOS;

    OrdenServicio orden;
    CodigoResultado resO = buscarPorID(idOrden, orden);
    if (resO != CodigoResultado::OK) return resO;

    bool estabaAbierta = orden.estaAbierta();
    CodigoResultado resAnular = orden.anular();
    if (resAnular != CodigoResultado::OK) return resAnular;

    CodigoResultado resOrd = GestorArchivos::sobrescribir<OrdenServicio>(RUTA_ORDENES, orden);
    if (resOrd != CodigoResultado::OK) return resOrd;

    if (estabaAbierta) {
        for (int i = 0; i < orden.getNumDetalles(); ++i) {
            DetalleOrden det;
            if (orden.getDetalle(i, det)) {
                Repuesto rep;
                if (GestorArchivos::leerPorID<Repuesto>(RUTA_REPUESTOS, det.getIdRepuesto(), rep) == CodigoResultado::OK) {
                    rep.setStock(rep.getStock() + det.getCantidad());
                    GestorArchivos::sobrescribir<Repuesto>(RUTA_REPUESTOS, rep);
                }
            }
        }
    }

    return CodigoResultado::OK;
}

float OperacionesOrdenes::calcularTotal(const OrdenServicio& orden) {
    return orden.calcularTotal();
}

CodigoResultado OperacionesOrdenes::listarPorEstado(const char* estadoBuscado,
                                                    OrdenServicio resultados[],
                                                    int& cantidad,
                                                    bool& hayMas) {
    cantidad = 0;
    hayMas   = false;
    if (!Validaciones::validarEstadoOrden(estadoBuscado)) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    CodigoResultado res = GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && Formatos::compararCadenasExactas(o.getEstado(), estadoBuscado)) {
            if (cantidad < MAX_RESULTADOS) {
                resultados[cantidad++] = o;
            } else {
                hayMas = true;
                return false;
            }
        }
        return true;
    });

    if (res != CodigoResultado::OK) return res;
    return (cantidad > 0) ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

CodigoResultado OperacionesOrdenes::listarPorVehiculo(int idVehiculo,
                                                      OrdenServicio resultados[],
                                                      int& cantidad,
                                                      bool& hayMas) {
    cantidad = 0;
    hayMas   = false;
    if (idVehiculo <= 0) return CodigoResultado::DATOS_INVALIDOS;

    CodigoResultado res = GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && o.getIdVehiculo() == idVehiculo) {
            if (cantidad < MAX_RESULTADOS) {
                resultados[cantidad++] = o;
            } else {
                hayMas = true;
                return false;
            }
        }
        return true;
    });

    if (res != CodigoResultado::OK) return res;
    return (cantidad > 0) ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

CodigoResultado OperacionesOrdenes::listarPorMecanico(int idMecanico,
                                                      OrdenServicio resultados[],
                                                      int& cantidad,
                                                      bool& hayMas) {
    cantidad = 0;
    hayMas   = false;
    if (idMecanico <= 0) return CodigoResultado::DATOS_INVALIDOS;

    CodigoResultado res = GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && o.getIdMecanico() == idMecanico) {
            if (cantidad < MAX_RESULTADOS) {
                resultados[cantidad++] = o;
            } else {
                hayMas = true;
                return false;
            }
        }
        return true;
    });

    if (res != CodigoResultado::OK) return res;
    return (cantidad > 0) ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

} // namespace tm_v3