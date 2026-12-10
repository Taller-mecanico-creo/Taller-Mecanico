#include "Validaciones.hpp"
#include "Formatos.hpp"
#include <cctype>
#include <cstring>

namespace tm_v3 {

bool Validaciones::textoNoVacio(const char* texto) {
    return texto != nullptr && texto[0] != '\0';
}

bool Validaciones::esBisiesto(int anio) {
    if (anio <= 0) return false;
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

bool Validaciones::validarFecha(const char* f) {
    if (!textoNoVacio(f) || std::strlen(f) != 10) return false;
    if (f[4] != '-' || f[7] != '-') return false;

    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(f[i]))) return false;
    }

    int anio = (f[0] - '0') * 1000 + (f[1] - '0') * 100 + (f[2] - '0') * 10 + (f[3] - '0');
    int mes  = (f[5] - '0') * 10 + (f[6] - '0');
    int dia  = (f[8] - '0') * 10 + (f[9] - '0');

    return validarFecha(dia, mes, anio);
}

bool Validaciones::validarPlaca(const char* placa) {
    if (!textoNoVacio(placa)) return false;
    const std::size_t len = std::strlen(placa);
    if (len < 6 || len > 7) return false;

    for (std::size_t i = 0; i < len; ++i) {
        const unsigned char c = static_cast<unsigned char>(placa[i]);
        if (!std::isalnum(c)) return false;
    }
    return true;
}

bool Validaciones::validarCedula(const char* cedula) {
    if (!textoNoVacio(cedula)) return false;
    int i = 0;
    if ((cedula[0] == 'V' || cedula[0] == 'v' ||
         cedula[0] == 'E' || cedula[0] == 'e' ||
         cedula[0] == 'J' || cedula[0] == 'j') && cedula[1] == '-') {
        i = 2;
    }
    if (cedula[i] == '\0') return false;
    while (cedula[i] != '\0') {
        if (!std::isdigit(static_cast<unsigned char>(cedula[i]))) return false;
        ++i;
    }
    return true;
}

bool Validaciones::validarEspecialidad(const char* especialidad) {
    if (!textoNoVacio(especialidad)) return false;
    const char* permitidas[5] = {"MOTOR", "FRENOS", "ELECTRICIDAD", "SUSPENSION", "GENERAL"};
    for (int k = 0; k < 5; ++k) {
        if (Formatos::compararCadenasExactas(especialidad, permitidas[k])) return true;
    }
    return false;
}

bool Validaciones::validarEstadoOrden(const char* estado) {
    if (!textoNoVacio(estado)) return false;
    return Formatos::compararCadenasExactas(estado, "ABIERTA") ||
           Formatos::compararCadenasExactas(estado, "CERRADA") ||
           Formatos::compararCadenasExactas(estado, "ANULADA");
}

bool Validaciones::esCancelar(const char* texto) {
    if (!textoNoVacio(texto)) return false;
    const char* palabra = "cancelar";
    int i = 0;
    while (texto[i] != '\0' && palabra[i] != '\0') {
        if (Formatos::aMinuscula(texto[i]) != palabra[i]) return false;
        ++i;
    }
    return texto[i] == '\0' && palabra[i] == '\0';
}

} // namespace tm_v3