#ifndef INVENTARIO_H
#define INVENTARIO_H

#include "Equipo.h"
#include <array>
#include <string>
#include <vector>

class Inventario {
private:
    std::vector<Equipo> equipos;
    const std::array<std::string, 3> zonasValidas = {"Norte", "Sur", "Este"};

    Equipo* buscarEquipo(const std::string& codigo);
    const Equipo* buscarEquipo(const std::string& codigo) const;
    bool zonaValida(const std::string& zona) const;

public:
    void agregarEquipo(const Equipo& equipo);

    // Operaciones del núcleo
    bool prestar(const std::string& codigo);
    bool devolver(const std::string& codigo);
    bool iniciarMantenimiento(const std::string& codigo);
    bool finalizarMantenimiento(const std::string& codigo);
    bool trasladar(const std::string& codigo, const std::string& destino);

    // Consultas del núcleo
    int contarDisponibles(const std::string& zona) const;
    int consultarPrestamos(const std::string& codigo) const;
};

#endif