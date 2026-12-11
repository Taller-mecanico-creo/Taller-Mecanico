#include "Reportes.hpp"
#include "OrdenServicio.hpp"
#include "../persistencia/GestorArchivos.hpp"
#include "../vehiculos/Vehiculo.hpp"
#include "../mecanicos/Mecanico.hpp"
#include "../repuestos/Repuesto.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>

namespace tm_v3 {

namespace {
bool copiarArchivoBinario(const char* origen, const char* destino) {
    std::ifstream in(origen, std::ios::binary);
    if (!in.is_open()) return false;
    std::ofstream out(destino, std::ios::binary | std::ios::out);
    if (!out.is_open()) {
        in.close();
        return false;
    }
    out << in.rdbuf();
    bool ok = out.good();
    in.close();
    out.close();
    return ok;
}
} // namespace

CodigoResultado Reportes::ingresosPorRangoFechas(const char* fechaInicio,
                                                 const char* fechaFin,
                                                 int& ordenesCerradas,
                                                 float& totalManoObra,
                                                 float& totalRepuestos,
                                                 float& totalGeneral) {
    ordenesCerradas = 0;
    totalManoObra   = 0.0f;
    totalRepuestos  = 0.0f;
    totalGeneral    = 0.0f;

    if (!Validaciones::validarFecha(fechaInicio) || !Validaciones::validarFecha(fechaFin)) {
        return CodigoResultado::DATOS_INVALIDOS;
    }
    if (std::strcmp(fechaInicio, fechaFin) > 0) {
        return CodigoResultado::DATOS_INVALIDOS;
    }

    CodigoResultado res = GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && o.estaCerrada()) {
            const char* fCierre = o.getFechaCierre();
            if (std::strcmp(fCierre, fechaInicio) >= 0 && std::strcmp(fCierre, fechaFin) <= 0) {
                ++ordenesCerradas;
                float mo  = o.getManoObra();
                float tot = o.calcularTotal();
                totalManoObra  += mo;
                totalRepuestos += (tot - mo);
                totalGeneral   += tot;
            }
        }
        return true;
    });

    if (res != CodigoResultado::OK) return res;
    return (ordenesCerradas > 0) ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

CodigoResultado Reportes::topRepuestosMasUsados(EstadisticaRepuesto ranking[], int& cantidad) {
    cantidad = 0;

    // Acumulamos primero todos los repuestos activos (máximo MAX_RESULTADOS)
    EstadisticaRepuesto temp[MAX_RESULTADOS];
    int totalTemp = 0;

    CodigoResultado resRep = GestorArchivos::recorrer<Repuesto>(RUTA_REPUESTOS, [&](const Repuesto& r) {
        if (!r.isEliminado() && totalTemp < MAX_RESULTADOS) {
            temp[totalTemp].idRepuesto           = r.getId();
            temp[totalTemp].cantidadTotalUsada   = 0;
            temp[totalTemp].ingresoTotalGenerado = 0.0f;
            Formatos::copiarCadenaSegura(temp[totalTemp].codigo, sizeof(temp[totalTemp].codigo), r.getCodigo());
            Formatos::copiarCadenaSegura(temp[totalTemp].nombre, sizeof(temp[totalTemp].nombre), r.getNombre());
            ++totalTemp;
        }
        return totalTemp < MAX_RESULTADOS;
    });

    if (resRep != CodigoResultado::OK) return resRep;
    if (totalTemp == 0) return CodigoResultado::NO_EXISTE;

    // Sumar cantidades desde órdenes no eliminadas ni anuladas
    GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && !o.estaAnulada()) {
            DetalleOrden det;
            for (int i = 0; i < o.getNumDetalles(); ++i) {
                if (o.getDetalle(i, det)) {
                    for (int k = 0; k < totalTemp; ++k) {
                        if (temp[k].idRepuesto == det.getIdRepuesto()) {
                            temp[k].cantidadTotalUsada   += det.getCantidad();
                            temp[k].ingresoTotalGenerado += det.getSubtotal();
                            break;
                        }
                    }
                }
            }
        }
        return true;
    });

    // Ordenar descendente por cantidadTotalUsada (Burbuja simple sobre arreglo fijo pequeño)
    for (int i = 0; i < totalTemp - 1; ++i) {
        for (int j = 0; j < totalTemp - 1 - i; ++j) {
            if (temp[j].cantidadTotalUsada < temp[j + 1].cantidadTotalUsada) {
                EstadisticaRepuesto aux = temp[j];
                temp[j] = temp[j + 1];
                temp[j + 1] = aux;
            }
        }
    }

    for (int i = 0; i < totalTemp && cantidad < MAX_TOP_REPUESTOS; ++i) {
        if (temp[i].cantidadTotalUsada > 0) {
            ranking[cantidad++] = temp[i];
        }
    }

    return (cantidad > 0) ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

CodigoResultado Reportes::cargaPorMecanico(EstadisticaMecanico listado[], int& cantidad, bool& hayMas) {
    cantidad = 0;
    hayMas   = false;

    CodigoResultado resMec = GestorArchivos::recorrer<Mecanico>(RUTA_MECANICOS, [&](const Mecanico& m) {
        if (!m.isEliminado()) {
            if (cantidad < MAX_RESULTADOS) {
                listado[cantidad].idMecanico      = m.getId();
                listado[cantidad].ordenesAbiertas = 0;
                listado[cantidad].ordenesCerradas = 0;
                listado[cantidad].totalFacturado  = 0.0f;
                Formatos::copiarCadenaSegura(listado[cantidad].nombre, sizeof(listado[cantidad].nombre), m.getNombre());
                Formatos::copiarCadenaSegura(listado[cantidad].especialidad, sizeof(listado[cantidad].especialidad), m.getEspecialidad());
                ++cantidad;
            } else {
                hayMas = true;
                return false;
            }
        }
        return true;
    });

    if (resMec != CodigoResultado::OK) return resMec;
    if (cantidad == 0) return CodigoResultado::NO_EXISTE;

    GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && !o.estaAnulada()) {
            for (int i = 0; i < cantidad; ++i) {
                if (listado[i].idMecanico == o.getIdMecanico()) {
                    if (o.estaAbierta()) {
                        ++listado[i].ordenesAbiertas;
                    } else if (o.estaCerrada()) {
                        ++listado[i].ordenesCerradas;
                        listado[i].totalFacturado += o.calcularTotal();
                    }
                    break;
                }
            }
        }
        return true;
    });

    return CodigoResultado::OK;
}

CodigoResultado Reportes::vehiculosMayorInversion(EstadisticaVehiculo ranking[], int& cantidad) {
    cantidad = 0;
    EstadisticaVehiculo temp[MAX_RESULTADOS];
    int totalTemp = 0;

    CodigoResultado resV = GestorArchivos::recorrer<Vehiculo>(RUTA_VEHICULOS, [&](const Vehiculo& v) {
        if (!v.isEliminado() && totalTemp < MAX_RESULTADOS) {
            temp[totalTemp].idVehiculo      = v.getId();
            temp[totalTemp].cantidadOrdenes = 0;
            temp[totalTemp].inversionTotal  = 0.0f;
            Formatos::copiarCadenaSegura(temp[totalTemp].placa, sizeof(temp[totalTemp].placa), v.getPlaca());
            std::snprintf(temp[totalTemp].marcaModelo, sizeof(temp[totalTemp].marcaModelo),
                          "%s %s", v.getMarca(), v.getModelo());
            ++totalTemp;
        }
        return totalTemp < MAX_RESULTADOS;
    });

    if (resV != CodigoResultado::OK) return resV;
    if (totalTemp == 0) return CodigoResultado::NO_EXISTE;

    GestorArchivos::recorrer<OrdenServicio>(RUTA_ORDENES, [&](const OrdenServicio& o) {
        if (!o.isEliminado() && o.estaCerrada()) {
            for (int i = 0; i < totalTemp; ++i) {
                if (temp[i].idVehiculo == o.getIdVehiculo()) {
                    ++temp[i].cantidadOrdenes;
                    temp[i].inversionTotal += o.calcularTotal();
                    break;
                }
            }
        }
        return true;
    });

    for (int i = 0; i < totalTemp - 1; ++i) {
        for (int j = 0; j < totalTemp - 1 - i; ++j) {
            if (temp[j].inversionTotal < temp[j + 1].inversionTotal) {
                EstadisticaVehiculo aux = temp[j];
                temp[j] = temp[j + 1];
                temp[j + 1] = aux;
            }
        }
    }

    for (int i = 0; i < totalTemp && cantidad < MAX_TOP_REPUESTOS; ++i) {
        if (temp[i].inversionTotal > 0.0f) {
            ranking[cantidad++] = temp[i];
        }
    }

    return (cantidad > 0) ? CodigoResultado::OK : CodigoResultado::NO_EXISTE;
}

bool Reportes::crearRespaldoDatos(const char* carpetaDestino) {
    if (!Validaciones::textoNoVacio(carpetaDestino)) return false;
    GestorArchivos::crearDirectorio(carpetaDestino);

    char dstTaller[256], dstVeh[256], dstMec[256], dstRep[256], dstOrd[256];
    Formatos::concatenarRuta(dstTaller, carpetaDestino, "taller.bin");
    Formatos::concatenarRuta(dstVeh,    carpetaDestino, "vehiculos.bin");
    Formatos::concatenarRuta(dstMec,    carpetaDestino, "mecanicos.bin");
    Formatos::concatenarRuta(dstRep,    carpetaDestino, "repuestos.bin");
    Formatos::concatenarRuta(dstOrd,    carpetaDestino, "ordenes.bin");

    bool ok1 = copiarArchivoBinario(RUTA_TALLER,    dstTaller);
    bool ok2 = copiarArchivoBinario(RUTA_VEHICULOS, dstVeh);
    bool ok3 = copiarArchivoBinario(RUTA_MECANICOS, dstMec);
    bool ok4 = copiarArchivoBinario(RUTA_REPUESTOS, dstRep);
    bool ok5 = copiarArchivoBinario(RUTA_ORDENES,   dstOrd);

    return ok1 && ok2 && ok3 && ok4 && ok5;
}

bool Reportes::verificarIntegridadArchivos(char reporteTexto[], int tamBuffer) {
    if (reporteTexto == nullptr || tamBuffer <= 0) return false;

    ArchivoHeader hV = {0, 0, 0, 0}, hM = {0, 0, 0, 0}, hR = {0, 0, 0, 0}, hO = {0, 0, 0, 0};
    bool okV = GestorArchivos::leerHeader(RUTA_VEHICULOS, hV);
    bool okM = GestorArchivos::leerHeader(RUTA_MECANICOS, hM);
    bool okR = GestorArchivos::leerHeader(RUTA_REPUESTOS, hR);
    bool okO = GestorArchivos::leerHeader(RUTA_ORDENES,   hO);

    std::snprintf(reporteTexto, static_cast<std::size_t>(tamBuffer),
        "Estado de archivos binarios:\n"
        " - vehiculos.bin : %s (Total: %d | Activos: %d | Proximo ID: %d)\n"
        " - mecanicos.bin : %s (Total: %d | Activos: %d | Proximo ID: %d)\n"
        " - repuestos.bin : %s (Total: %d | Activos: %d | Proximo ID: %d)\n"
        " - ordenes.bin   : %s (Total: %d | Activos: %d | Proximo ID: %d)\n",
        okV ? "OK" : "ERROR", hV.cantidadRegistros, hV.registrosActivos, hV.proximoID,
        okM ? "OK" : "ERROR", hM.cantidadRegistros, hM.registrosActivos, hM.proximoID,
        okR ? "OK" : "ERROR", hR.cantidadRegistros, hR.registrosActivos, hR.proximoID,
        okO ? "OK" : "ERROR", hO.cantidadRegistros, hO.registrosActivos, hO.proximoID);

    return okV && okM && okR && okO;
}

} // namespace tm_v3