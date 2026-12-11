#include "OperacionesRepuestos.hpp"
#include "../persistencia/GestorArchivos.hpp"
#include "../ordenes/OperacionesOrdenes.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"

namespace tm_v3 {

CodigoResultado OperacionesRepuestos::registrar(Repuesto datos, int& idAsignado) {
    idAsignado = 0;
    if (!datos.estaCompleto()) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    Repuesto existente;
    if (buscarPorCodigo(datos.getCodigo(), existente) == CodigoResultado::OK) {
        return CodigoResultado::DUPLICADO;
    }

    return GestorArchivos::guardar<Repuesto>(RUTA_REPUESTOS, datos, idAsignado);
}

CodigoResultado OperacionesRepuestos::buscarPorID(int id, Repuesto& salida, long* posBytesLeida) {
    CodigoResultado res = GestorArchivos::leerPorID<Repuesto>(RUTA_REPUESTOS, id, salida, posBytesLeida);
    if (res != CodigoResultado::OK) return res;
    if (salida.isEliminado()) return CodigoResultado::ELIMINADO;
    return CodigoResultado::OK;
}

CodigoResultado OperacionesRepuestos::buscarPorCodigo(const char* codigo, Repuesto& salida) {
    if (!Validaciones::textoNoVacio(codigo)) return CodigoResultado::DATOS_INVALIDOS;

    bool encontrado = false;
    CodigoResultado res = GestorArchivos::recorrer<Repuesto>(RUTA_REPUESTOS, [&](const Repuesto& r) {
        if (!r.isEliminado() && Formatos::compararCadenasExactas(r.getCodigo(), codigo)) {
            salida = r;
            encontrado = true;
            return false;
        }
        return true;
    });

    if (res != CodigoResultado::OK) return res;
    return encontrado ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

CodigoResultado OperacionesRepuestos::buscarPorNombreParcial(const char* subcadena, Repuesto resultados[], int& cantidad, bool& hayMas) {
    cantidad = 0;
    hayMas   = false;
    if (!Validaciones::textoNoVacio(subcadena)) return CodigoResultado::DATOS_INVALIDOS;

    CodigoResultado res = GestorArchivos::recorrer<Repuesto>(RUTA_REPUESTOS, [&](const Repuesto& r) {
        if (!r.isEliminado() && Formatos::compararSubcadenaIgnoreCase(r.getNombre(), subcadena)) {
            if (cantidad < MAX_RESULTADOS) {
                resultados[cantidad++] = r;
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

CodigoResultado OperacionesRepuestos::registrarEntradaMercancia(int idRepuesto, int cantidad, int& nuevoStock) {
    if (cantidad <= 0) return CodigoResultado::DATOS_INVALIDOS;

    Repuesto r;
    CodigoResultado res = buscarPorID(idRepuesto, r);
    if (res != CodigoResultado::OK) return res;

    if (!r.setStock(r.getStock() + cantidad)) return CodigoResultado::DATOS_INVALIDOS;
    nuevoStock = r.getStock();

    return GestorArchivos::sobrescribir<Repuesto>(RUTA_REPUESTOS, r);
}

CodigoResultado OperacionesRepuestos::listarActivos(Repuesto resultados[], int& cantidad, bool& hayMas) {
    cantidad = 0;
    hayMas   = false;

    CodigoResultado res = GestorArchivos::recorrer<Repuesto>(RUTA_REPUESTOS, [&](const Repuesto& r) {
        if (!r.isEliminado()) {
            if (cantidad < MAX_RESULTADOS) {
                resultados[cantidad++] = r;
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

CodigoResultado OperacionesRepuestos::listarBajoStock(Repuesto resultados[], int& cantidad, bool& hayMas) {
    cantidad = 0;
    hayMas   = false;

    CodigoResultado res = GestorArchivos::recorrer<Repuesto>(RUTA_REPUESTOS, [&](const Repuesto& r) {
        if (!r.isEliminado() && r.tieneBajoStock()) {
            if (cantidad < MAX_RESULTADOS) {
                resultados[cantidad++] = r;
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

CodigoResultado OperacionesRepuestos::cambiarPrecio(int idRepuesto, float nuevoPrecio) {
    if (nuevoPrecio <= 0.0f) return CodigoResultado::DATOS_INVALIDOS;

    Repuesto r;
    CodigoResultado res = buscarPorID(idRepuesto, r);
    if (res != CodigoResultado::OK) return res;

    if (!r.setPrecio(nuevoPrecio)) return CodigoResultado::DATOS_INVALIDOS;
    return GestorArchivos::sobrescribir<Repuesto>(RUTA_REPUESTOS, r);
}

CodigoResultado OperacionesRepuestos::eliminar(int idRepuesto) {
    Repuesto r;
    CodigoResultado res = buscarPorID(idRepuesto, r);
    if (res != CodigoResultado::OK) return res;

    if (OperacionesOrdenes::repuestoUsadoEnOrdenes(idRepuesto)) {
        return CodigoResultado::TIENE_RELACIONES;
    }

    return GestorArchivos::eliminar<Repuesto>(RUTA_REPUESTOS, idRepuesto);
}

} // namespace tm_v3