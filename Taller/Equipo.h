#ifndef EQUIPO_H
#define EQUIPO_H

#include <string>

class Equipo {
private:
    std::string codigo;
    std::string zona;
    bool prestado;
    bool enMantenimiento;
    int prestamos;

public:
    Equipo(const std::string& codigo, const std::string& zona);

    // Getters
    std::string getCodigo() const;
    std::string getZona() const;
    int getPrestamos() const;
    bool estaDisponible() const;

    // Transiciones de estado protegidas
    bool prestar();
    bool devolver();
    bool iniciarMantenimiento();
    bool finalizarMantenimiento();
    bool trasladar(const std::string& destino);
};

#endif