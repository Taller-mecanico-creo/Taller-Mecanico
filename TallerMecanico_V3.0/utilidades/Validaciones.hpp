#ifndef VALIDACIONES_HPP
#define VALIDACIONES_HPP

namespace tm_v3 {

class Validaciones {
public:
    Validaciones() = delete;
    Validaciones(const Validaciones&) = delete;
    Validaciones& operator=(const Validaciones&) = delete;

    static bool esBisiesto(int anio);
    static bool validarFecha(int dia, int mes, int anio);
    static bool validarPlaca(const char* placa);
    static bool validarCedula(const char* cedula);
};

} // namespace tm_v3

#endif