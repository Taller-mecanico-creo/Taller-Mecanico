#include "Inventario.h"
#include <algorithm>

Equipo* Inventario::buscarEquipo(const std::string& codigo) {
    for (auto& equipo : equipos) {
        if (equipo.getCodigo() == codigo) {
            return &equipo;
        }
    }
    return nullptr;
}

const Equipo* Inventario::buscarEquipo(const std::string& codigo) const {
    for (const auto& equipo : equipos) {
        if (equipo.getCodigo() == codigo) {
            return &equipo;
        }
    }
    return nullptr;
}

bool Inventario::zonaValida(const std::string& zona) const {
    return std::find(zonasValidas.begin(), zonasValidas.end(), zona) != zonasValidas.end();
}

void Inventario::agregarEquipo(const Equipo& equipo) {
    equipos.push_back(equipo);
}

bool Inventario::prestar(const std::string& codigo) {
    Equipo* equipo = buscarEquipo(codigo);
    if (equipo == nullptr) {
        return false;
    }
    return equipo->prestar();
}

bool Inventario::devolver(const std::string& codigo) {
    Equipo* equipo = buscarEquipo(codigo);
    if (equipo == nullptr) {
        return false;
    }
    return equipo->devolver();
}

bool Inventario::iniciarMantenimiento(const std::string& codigo) {
    Equipo* equipo = buscarEquipo(codigo);
    if (equipo == nullptr) {
        return false;
    }
    return equipo->iniciarMantenimiento();
}

bool Inventario::finalizarMantenimiento(const std::string& codigo) {
    Equipo* equipo = buscarEquipo(codigo);
    if (equipo == nullptr) {
        return false;
    }
    return equipo->finalizarMantenimiento();
}

bool Inventario::trasladar(const std::string& codigo, const std::string& destino) {
    if (!zonaValida(destino)) {
        return false;
    }
    Equipo* equipo = buscarEquipo(codigo);
    if (equipo == nullptr) {
        return false;
    }
    return equipo->trasladar(destino);
}

int Inventario::contarDisponibles(const std::string& zona) const {
    int total = 0;
    for (const auto& equipo : equipos) {
        if (equipo.getZona() == zona && equipo.estaDisponible()) {
            ++total;
        }
    }
    return total;
}

int Inventario::consultarPrestamos(const std::string& codigo) const {
    const Equipo* equipo = buscarEquipo(codigo);
    if (equipo == nullptr) {
        return -1;
    }
    return equipo->getPrestamos();
}