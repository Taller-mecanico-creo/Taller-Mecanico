#include "Validaciones.hpp"
#include <cctype>
#include <cstring>

namespace tm_v3 {

bool Validaciones::esBisiesto(int anio) {
    if (anio <= 0) {
        return false;
    }
    return (anio % 4 == 0 && anio % 100 != 0) || (anio % 400 == 0);
}

bool Validaciones::validarFecha(int dia, int mes, int anio) {
    if (anio < 1900 || anio > 2100 || mes < 1 || mes > 12) {
        return false;
    }

    int diasPorMes[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mes == 2 && esBisiesto(anio)) {
        diasPorMes[1] = 29;
    }

    return dia >= 1 && dia <= diasPorMes[mes - 1];
}

bool Validaciones::validarPlaca(const char* placa) {
    if (placa == nullptr) {
        return false;
    }

    const std::size_t len = std::strlen(placa);
    if (len < 6 || len > 8) {
        return false;
    }

    bool tieneLetra = false;
    bool tieneNumero = false;

    for (std::size_t i = 0; i < len; ++i) {
        const unsigned char c = static_cast<unsigned char>(placa[i]);
        if (std::isalpha(c)) {
            tieneLetra = true;
        } else if (std::isdigit(c)) {
            tieneNumero = true;
        } else if (c != '-') {
            return false;
        }
    }

    return tieneLetra && tieneNumero;
}

bool Validaciones::validarCedula(const char* cedula) {
    if (cedula == nullptr) {
        return false;
    }

    const std::size_t len = std::strlen(cedula);
    if (len < 6 || len > 15) {
        return false;
    }

    for (std::size_t i = 0; i < len; ++i) {
        const unsigned char c = static_cast<unsigned char>(cedula[i]);
        if (!std::isdigit(c) && c != '-' && c != 'V' && c != 'E' && c != 'J' && c != 'G') {
            return false;
        }
    }

    return true;
}

} // namespace tm_v3