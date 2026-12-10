// utilidades/Formatos.hpp
#ifndef FORMATOS_HPP
#define FORMATOS_HPP

#include <cstddef>
#include <ctime>

namespace tm_v3 {

class Formatos {
public:
    Formatos() = delete;
    Formatos(const Formatos&) = delete;
    Formatos& operator=(const Formatos&) = delete;

    static char aMinuscula(char c);
    static bool compararCadenasExactas(const char* s1, const char* s2);
    static bool compararSubcadenaIgnoreCase(const char* texto, const char* subcadena);
    static void copiarCadenaSegura(char* destino, std::size_t tamDestino, const char* origen);
    static void concatenarRuta(char* destino, const char* carpeta, const char* archivo);
    static void formatearFechaTimeT(std::time_t timestamp, char* destino, std::size_t tamDestino);
};

} // namespace tm_v3

#endif