// utilidades/Formatos.cpp
#include "Formatos.hpp"
#include <cctype>
#include <cstdio>
#include <cstring>

namespace tm_v3 {

char Formatos::aMinuscula(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

bool Formatos::compararCadenasExactas(const char* s1, const char* s2) {
    if (s1 == nullptr || s2 == nullptr) return false;
    return std::strcmp(s1, s2) == 0;
}

bool Formatos::compararSubcadenaIgnoreCase(const char* texto, const char* subcadena) {
    if (texto == nullptr || subcadena == nullptr) return false;
    for (int i = 0; texto[i] != '\0'; ++i) {
        int k = 0;
        while (texto[i + k] != '\0' && subcadena[k] != '\0' &&
               aMinuscula(texto[i + k]) == aMinuscula(subcadena[k])) {
            ++k;
        }
        if (subcadena[k] == '\0') return true;
    }
    return false;
}

void Formatos::copiarCadenaSegura(char* destino, std::size_t tamDestino, const char* origen) {
    if (destino == nullptr || tamDestino == 0) return;
    destino[0] = '\0';
    if (origen == nullptr) return;
    std::strncpy(destino, origen, tamDestino - 1);
    destino[tamDestino - 1] = '\0';
}

void Formatos::concatenarRuta(char* destino, const char* carpeta, const char* archivo) {
    if (destino == nullptr || carpeta == nullptr || archivo == nullptr) return;
    int i = 0;
    while (carpeta[i] != '\0') { destino[i] = carpeta[i]; ++i; }
    destino[i++] = '/';
    int j = 0;
    while (archivo[j] != '\0') { destino[i++] = archivo[j++]; }
    destino[i] = '\0';
}

void Formatos::formatearFechaTimeT(std::time_t timestamp, char* destino, std::size_t tamDestino) {
    if (destino == nullptr || tamDestino < 20) return;
    std::tm* info = std::localtime(&timestamp);
    if (info == nullptr) {
        destino[0] = '\0';
        return;
    }
    std::snprintf(destino, tamDestino, "%04d-%02d-%02d %02d:%02d:%02d",
                  info->tm_year + 1900, info->tm_mon + 1, info->tm_mday,
                  info->tm_hour, info->tm_min, info->tm_sec);
}

} // namespace tm_v3