#include "OperacionesVehiculos.hpp"
#include "../persistencia/GestorArchivos.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"

namespace tm_v3 {

CodigoResultado OperacionesVehiculos::agregar(Vehiculo datos, int& idAsignado) {
    idAsignado = 0;
    if (!datos.estaCompleto()) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    Vehiculo existente;
    if (buscarPorPlaca(datos.getPlaca(), existente) == CodigoResultado::OK) {
        return CodigoResultado::DUPLICADO;
    }

    return GestorArchivos::guardar<Vehiculo>(RUTA_VEHICULOS, datos, idAsignado);
}

CodigoResultado OperacionesVehiculos::buscarPorID(int id, Vehiculo& salida, long* posBytesLeida) {
    CodigoResultado res = GestorArchivos::leerPorID<Vehiculo>(RUTA_VEHICULOS, id, salida, posBytesLeida);
    if (res != CodigoResultado::OK) return res;
    if (salida.isEliminado()) return CodigoResultado::ELIMINADO;
    return CodigoResultado::OK;
}

CodigoResultado OperacionesVehiculos::buscarPorPlaca(const char* placa, Vehiculo& salida) {
    if (!Validaciones::textoNoVacio(placa)) return CodigoResultado::DATOS_INVALIDOS;

    bool encontrado = false;
    CodigoResultado res = GestorArchivos::recorrer<Vehiculo>(RUTA_VEHICULOS, [&](const Vehiculo& v) {
        if (!v.isEliminado() && Formatos::compararCadenasExactas(v.getPlaca(), placa)) {
            salida = v;
            encontrado = true;
            return false;
        }
        return true;
    });

    if (res != CodigoResultado::OK) return res;
    return encontrado ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

CodigoResultado OperacionesVehiculos::buscarPorPropietario(const char* subcadena, Vehiculo resultados[], int& cantidad, bool& hayMas) {
    cantidad = 0;
    hayMas   = false;
    if (!Validaciones::textoNoVacio(subcadena)) return CodigoResultado::DATOS_INVALIDOS;

    CodigoResultado res = GestorArchivos::recorrer<Vehiculo>(RUTA_VEHICULOS, [&](const Vehiculo& v) {
        if (!v.isEliminado() && Formatos::compararSubcadenaIgnoreCase(v.getNombrePropietario(), subcadena)) {
            if (cantidad < MAX_RESULTADOS) {
                resultados[cantidad++] = v;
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

CodigoResultado OperacionesVehiculos::listarActivos(Vehiculo resultados[], int& cantidad, bool& hayMas) {
    cantidad = 0;
    hayMas   = false;

    CodigoResultado res = GestorArchivos::recorrer<Vehiculo>(RUTA_VEHICULOS, [&](const Vehiculo& v) {
        if (!v.isEliminado()) {
            if (cantidad < MAX_RESULTADOS) {
                resultados[cantidad++] = v;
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

CodigoResultado OperacionesVehiculos::actualizar(int id, const char* marca, const char* modelo, int anio,
                                                 const char* nombreProp, const char* cedulaProp, const char* telefonoProp) {
    Vehiculo actual;
    CodigoResultado res = buscarPorID(id, actual);
    if (res != CodigoResultado::OK) return res;

    Vehiculo copia = actual;
    if (!copia.setMarca(marca) ||
        !copia.setModelo(modelo) ||
        !copia.setAnio(anio) ||
        !copia.setNombrePropietario(nombreProp) ||
        !copia.setCedulaPropietario(cedulaProp) ||
        !copia.setTelefonoPropietario(telefonoProp)) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    return GestorArchivos::sobrescribir<Vehiculo>(RUTA_VEHICULOS, copia);
}

CodigoResultado OperacionesVehiculos::eliminar(int id) {
    Vehiculo v;
    CodigoResultado res = buscarPorID(id, v);
    if (res != CodigoResultado::OK) return res;

    // TODO Paso 4: verificar que no tenga órdenes asociadas en ordenes.bin

    return GestorArchivos::eliminar<Vehiculo>(RUTA_VEHICULOS, id);
}

} // namespace tm_v3