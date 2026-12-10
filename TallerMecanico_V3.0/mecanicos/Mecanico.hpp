#ifndef MECANICO_HPP
#define MECANICO_HPP

#include <cstddef>
#include <ctime>
#include <type_traits>

namespace tm_v3 {

class GestorArchivos;

class Mecanico {
private:
    int id;
    char nombre[100];
    char cedula[20];
    char especialidad[20];
    char fechaIngreso[11];

    bool eliminado;
    std::time_t fechaCreacion;
    std::time_t fechaUltimaModificacion;

    friend class GestorArchivos;
    void setId(int nuevoId);
    void setEliminado(bool estado);
    void setFechaCreacion(std::time_t fecha);
    void setFechaUltimaModificacion(std::time_t fecha);

public:
    Mecanico();
    Mecanico(const char* nombre,
             const char* cedula,
             const char* especialidad,
             const char* fechaIngreso);

    int getId() const;
    const char* getNombre() const;
    const char* getCedula() const;
    const char* getEspecialidad() const;
    const char* getFechaIngreso() const;
    bool isEliminado() const;
    std::time_t getFechaCreacion() const;
    std::time_t getFechaUltimaModificacion() const;

    bool setNombre(const char* nuevoNombre);
    bool setCedula(const char* nuevaCedula);
    bool setEspecialidad(const char* nuevaEspecialidad);
    bool setFechaIngreso(const char* nuevaFechaIngreso);

    bool estaCompleto() const;
    static std::size_t tamanioBytes();
};

static_assert(std::is_trivially_copyable<Mecanico>::value,
              "Mecanico debe ser trivialmente copiable para persistencia binaria");

} // namespace tm_v3

#endif