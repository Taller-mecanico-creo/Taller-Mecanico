#ifndef TALLER_HPP
#define TALLER_HPP

#include <cstddef>
#include <ctime>
#include <type_traits>

namespace tm_v3 {

class OperacionesTaller;

class Taller {
private:
    char nombre[100];
    char rif[20];
    char direccion[200];
    char telefono[20];
    std::time_t fechaCreacion;
    std::time_t fechaUltimaModificacion;

    friend class OperacionesTaller;
    void setFechaCreacion(std::time_t fecha);
    void setFechaUltimaModificacion(std::time_t fecha);

public:
    Taller();
    Taller(const char* nombre, const char* rif, const char* direccion, const char* telefono);

    const char* getNombre() const;
    const char* getRif() const;
    const char* getDireccion() const;
    const char* getTelefono() const;
    std::time_t getFechaCreacion() const;
    std::time_t getFechaUltimaModificacion() const;

    bool setNombre(const char* nuevoNombre);
    bool setRif(const char* nuevoRif);
    bool setDireccion(const char* nuevaDireccion);
    bool setTelefono(const char* nuevoTelefono);

    bool estaCompleto() const;
    static std::size_t tamanioBytes();
};

static_assert(sizeof(Taller) == 360,
              "El tamanio de Taller debe coincidir exactamente con el struct del Proyecto 2");
static_assert(std::is_trivially_copyable<Taller>::value,
              "Taller debe ser trivialmente copiable para persistencia binaria");

} // namespace tm_v3

#endif