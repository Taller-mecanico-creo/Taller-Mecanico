#ifndef REPORTES_HPP
#define REPORTES_HPP

#include "../utilidades/TiposBase.hpp"

namespace tm_v3 {

struct EstadisticaRepuesto {
    int   idRepuesto;
    char  codigo[20];
    char  nombre[100];
    int   cantidadTotalUsada;
    float ingresoTotalGenerado;
};

struct EstadisticaMecanico {
    int   idMecanico;
    char  nombre[100];
    char  especialidad[20];
    int   ordenesAbiertas;
    int   ordenesCerradas;
    float totalFacturado;
};

struct EstadisticaVehiculo {
    int   idVehiculo;
    char  placa[10];
    char  marcaModelo[105];
    int   cantidadOrdenes;
    float inversionTotal;
};

class Reportes {
public:
    Reportes() = delete;
    Reportes(const Reportes&) = delete;
    Reportes& operator=(const Reportes&) = delete;

    static CodigoResultado ingresosPorRangoFechas(const char* fechaInicio,
                                                  const char* fechaFin,
                                                  int& ordenesCerradas,
                                                  float& totalManoObra,
                                                  float& totalRepuestos,
                                                  float& totalGeneral);

    static CodigoResultado topRepuestosMasUsados(EstadisticaRepuesto ranking[],
                                                 int& cantidad);

    static CodigoResultado cargaPorMecanico(EstadisticaMecanico listado[],
                                            int& cantidad,
                                            bool& hayMas);

    static CodigoResultado vehiculosMayorInversion(EstadisticaVehiculo ranking[],
                                                   int& cantidad);

    static bool crearRespaldoDatos(const char* carpetaDestino);
    static bool verificarIntegridadArchivos(char reporteTexto[], int tamBuffer);
};

} // namespace tm_v3

#endif