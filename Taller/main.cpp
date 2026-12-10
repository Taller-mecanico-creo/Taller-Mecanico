#include "Inventario.h"
#include <iostream>
#include <string>

void imprimirResultado(bool operacionExitosa) {
    if (operacionExitosa) {
        std::cout << "OK\n";
    } else {
        std::cout << "RECHAZADO\n";
    }
}

int main() {
    Inventario inventario;
    inventario.agregarEquipo(Equipo("P1", "Norte"));
    inventario.agregarEquipo(Equipo("P2", "Norte"));
    inventario.agregarEquipo(Equipo("P3", "Sur"));
    inventario.agregarEquipo(Equipo("P4", "Sur"));
    inventario.agregarEquipo(Equipo("P5", "Este"));
    inventario.agregarEquipo(Equipo("P6", "Este"));

    std::string comando;
    while (std::cin >> comando) {
        if (comando == "fin") {
            break;
        }

        std::string argumento;
        if (!(std::cin >> argumento)) {
            break;
        }

        if (comando == "trasladar") {
            std::string destino;
            if (!(std::cin >> destino)) {
                break;
            }
            imprimirResultado(inventario.trasladar(argumento, destino));
        } else if (comando == "prestar") {
            imprimirResultado(inventario.prestar(argumento));
        } else if (comando == "devolver") {
            imprimirResultado(inventario.devolver(argumento));
        } else if (comando == "disponibles") {
            std::cout << inventario.contarDisponibles(argumento) << '\n';
        } else if (comando == "prestamos") {
            std::cout << inventario.consultarPrestamos(argumento) << '\n';
        } else if (comando == "mantenimiento") {
            imprimirResultado(inventario.iniciarMantenimiento(argumento));
        } else if (comando == "habilitar") {
            imprimirResultado(inventario.finalizarMantenimiento(argumento));
        } else {
            std::cout << "COMANDO INVALIDO\n";
        }
    }

    return 0;
}