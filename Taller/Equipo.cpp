#include "Equipo.h"

Equipo::Equipo(const std::string& codigo, const std::string& zona)
    : codigo(codigo),
      zona(zona),
      prestado(false),
      enMantenimiento(false),
      prestamos(0) {}

std::string Equipo::getCodigo() const {
    return codigo;
}

std::string Equipo::getZona() const {
    return zona;
}

int Equipo::getPrestamos() const {
    return prestamos;
}

bool Equipo::estaDisponible() const {
    return !prestado && !enMantenimiento;
}

bool Equipo::prestar() {
    if (!estaDisponible()) {
        return false;
    }
    prestado = true;
    ++prestamos;
    return true;
}

bool Equipo::devolver() {
    if (!prestado) {
        return false;
    }
    prestado = false;
    return true;
}

bool Equipo::iniciarMantenimiento() {
    if (!estaDisponible()) {
        return false;
    }
    enMantenimiento = true;
    return true;
}

bool Equipo::finalizarMantenimiento() {
    if (!enMantenimiento) {
        return false;
    }
    enMantenimiento = false;
    return true;
}

bool Equipo::trasladar(const std::string& destino) {
    if (!estaDisponible() || zona == destino) {
        return false;
    }
    zona = destino;
    return true;
}