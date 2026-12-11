#ifndef INTERFAZ_HPP
#define INTERFAZ_HPP

#include "../utilidades/TiposBase.hpp"
#include "../taller/Taller.hpp"
#include "../vehiculos/Vehiculo.hpp"
#include "../mecanicos/Mecanico.hpp"
#include "../repuestos/Repuesto.hpp"
#include "../ordenes/OrdenServicio.hpp"

namespace tm_v3 {

class Interfaz {
private:
    static void limpiarBuffer();
    static void pausar();
    static void leerCadena(const char* etiqueta, char* destino, int tamMaximo);
    static int  leerEntero(const char* etiqueta);
    static float leerFlotante(const char* etiqueta);
    static bool leerConfirmacion(const char* pregunta);

    static void imprimirCodigoError(CodigoResultado res);
    static void mostrarFichaVehiculo(const Vehiculo& v);
    static void mostrarFichaMecanico(const Mecanico& m);
    static void mostrarFichaRepuesto(const Repuesto& r);
    static void mostrarFichaOrden(const OrdenServicio& o);

    static void configurarTallerInicial();
    static void menuTaller();
    static void menuVehiculos();
    static void menuMecanicos();
    static void menuRepuestos();
    static void menuOrdenes();
    static void menuReportes();
    static void menuMantenimiento();

public:
    Interfaz() = delete;
    Interfaz(const Interfaz&) = delete;
    Interfaz& operator=(const Interfaz&) = delete;

    static void ejecutarAplicacion();
};

} // namespace tm_v3

#endif