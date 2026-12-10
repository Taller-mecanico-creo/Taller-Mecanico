#include "OperacionesMecanicos.hpp"
#include "../persistencia/GestorArchivos.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"

namespace tm_v3 {

int OperacionesMecanicos::contarOrdenesAbiertas(int idMecanico) {
    if (idMecanico <= 0) return 0;
    // TODO Ordenes: recorrer ordenes.bin y contar las no eliminadas con idMecanico y estado "ABIERTA"
    return 0;
}

CodigoResultado OperacionesMecanicos::buscarPorCedula(const char* cedula, Mecanico& salida) {
    if (!Validaciones::validarCedula(cedula)) return CodigoResultado::DATOS_INVALIDOS;

    bool encontrado = false;
    CodigoResultado res = GestorArchivos::recorrer<Mecanico>(RUTA_MECANICOS, [&](const Mecanico& m) {
        if (!m.isEliminado() && Formatos::compararCadenasExactas(m.getCedula(), cedula)) {
            salida = m;
            encontrado = true;
            return false;
        }
        return true;
    });

    if (res != CodigoResultado::OK) return res;
    return encontrado ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

CodigoResultado OperacionesMecanicos::obtenerPorID(int id, Mecanico& salida, long* posBytesLeida) {
    CodigoResultado res = GestorArchivos::leerPorID<Mecanico>(RUTA_MECANICOS, id, salida, posBytesLeida);
    if (res != CodigoResultado::OK) return res;
    if (salida.isEliminado()) return CodigoResultado::ELIMINADO;
    return CodigoResultado::OK;
}

CodigoResultado OperacionesMecanicos::registrar(Mecanico datos, int& idAsignado) {
    idAsignado = 0;
    if (!datos.estaCompleto()) return CodigoResultado::DATOS_INVALIDOS;

    Mecanico existente;
    if (buscarPorCedula(datos.getCedula(), existente) == CodigoResultado::OK) {
        return CodigoResultado::DUPLICADO;
    }

    return GestorArchivos::guardar<Mecanico>(RUTA_MECANICOS, datos, idAsignado);
}

CodigoResultado OperacionesMecanicos::listar(Mecanico resultados[], int& cantidad, bool& hayMas) {
    cantidad = 0;
    hayMas   = false;

    CodigoResultado res = GestorArchivos::recorrer<Mecanico>(RUTA_MECANICOS, [&](const Mecanico& m) {
        if (cantidad < MAX_RESULTADOS) {
            resultados[cantidad++] = m;
        } else {
            hayMas = true;
            return false;
        }
        return true;
    });

    if (res != CodigoResultado::OK) return res;
    return (cantidad > 0) ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

CodigoResultado OperacionesMecanicos::darDeBaja(int id) {
    Mecanico m;
    CodigoResultado res = obtenerPorID(id, m);
    if (res != CodigoResultado::OK) return res;

    if (contarOrdenesAbiertas(id) > 0) {
        return CodigoResultado::TIENE_RELACIONES;
    }

    return GestorArchivos::eliminar<Mecanico>(RUTA_MECANICOS, id);
}

} // namespace tm_v3