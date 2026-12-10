#ifndef VEHICULO_HPP
#define VEHICULO_HPP

#include <cstddef>
#include <ctime>
#include <type_traits>

namespace tm_v3 {

class GestorArchivos;

class Vehiculo {
private:
    int id;
    char placa[10];
    char marca[50];
    char modelo[50];
    int anio;
    int kilometraje;
    char nombrePropietario[100];
    char cedulaPropietario[20];
    char telefonoPropietario[20];

    bool eliminado;
    time_t fechaCreacion;
    time_t fechaUltimaModificacion;

    friend class GestorArchivos;
    void setId(int nuevoId);
    void setEliminado(bool estado);
    void setFechaCreacion(std::time_t fecha);
    void setFechaUltimaModificacion(std::time_t fecha);

public:
    Vehiculo();
    Vehiculo(const char* nuevaPlaca,
             const char* nuevaMarca,
             const char* nuevoModelo,
             int nuevoAnio,
             int nuevoKilometraje,
             const char* nuevoNombrePropietario,
             const char* nuevaCedulaPropietario,
             const char* nuevoTelefonoPropietario);

    int getId() const;
    const char* getPlaca() const;
    const char* getMarca() const;
    const char* getModelo() const;
    int getAnio() const;
    int getKilometraje() const;
    const char* getNombrePropietario() const;
    const char* getCedulaPropietario() const;
    const char* getTelefonoPropietario() const;
    bool isEliminado() const;
    time_t getFechaCreacion() const;
    time_t getFechaUltimaModificacion() const;

    bool setMarca(const char* nuevaMarca);
    bool setModelo(const char* nuevoModelo);
    bool setAnio(int nuevoAnio);
    bool setKilometraje(int nuevoKilometraje);
    bool setNombrePropietario(const char* nuevoNombre);
    bool setCedulaPropietario(const char* nuevaCedula);
    bool setTelefonoPropietario(const char* nuevoTelefono);
    bool establecerPlacaNormalizada(const char* placaNorm);

    bool estaCompleto() const;
    static std::size_t tamanioBytes();
};

static_assert(sizeof(Vehiculo) == 288,
              "El tamanio de Vehiculo debe coincidir exactamente con el struct del Proyecto 2");
static_assert(std::is_trivially_copyable<Vehiculo>::value,
              "Vehiculo debe ser trivialmente copiable para persistencia binaria");
            
} // namespace tm_v3

#endif