#ifndef VALIDACIONES_HPP
#define VALIDACIONES_HPP

namespace tm_v3 {

class Validaciones {
public:
    Validaciones() = delete;
    Validaciones(const Validaciones&) = delete;
    Validaciones& operator=(const Validaciones&) = delete;

    static bool textoNoVacio(const char* texto);
    static bool esBisiesto(int anio);
    static bool validarFecha(int dia, int mes, int anio);
    static bool validarFecha(const char* fechaISO); // Formato "YYYY-MM-DD"
    static bool validarPlaca(const char* placa);
    static bool validarCedula(const char* cedula);
    static bool validarEspecialidad(const char* especialidad);
    static bool validarEstadoOrden(const char* estado);
    static bool esCancelar(const char* texto);
};

} // namespace tm_v3

#endif