#ifndef REPUESTO_HPP
#define REPUESTO_HPP

#include <cstddef>
#include <ctime>
#include <type_traits>

namespace tm_v3 {

class GestorArchivos;

class Repuesto {
private:
    int   id;
    char  codigo[20];
    char  nombre[100];
    char  marca[50];
    float precio;
    int   stock;
    int   stockMinimo;

    bool eliminado;
    std::time_t fechaCreacion;
    std::time_t fechaUltimaModificacion;

    friend class GestorArchivos;
    void setId(int nuevoId);
    void setEliminado(bool estado);
    void setFechaCreacion(std::time_t fecha);
    void setFechaUltimaModificacion(std::time_t fecha);

public:
    Repuesto();
    Repuesto(const char* codigo, const char* nombre, const char* marca,
             float precio, int stock, int stockMinimo);

    int getId() const;
    const char* getCodigo() const;
    const char* getNombre() const;
    const char* getMarca() const;
    float getPrecio() const;
    int getStock() const;
    int getStockMinimo() const;
    bool isEliminado() const;
    std::time_t getFechaCreacion() const;
    std::time_t getFechaUltimaModificacion() const;

    bool setCodigo(const char* nuevoCodigo);
    bool setNombre(const char* nuevoNombre);
    bool setMarca(const char* nuevaMarca);
    bool setPrecio(float nuevoPrecio);
    bool setStock(int nuevoStock);
    bool setStockMinimo(int nuevoStockMinimo);

    bool tieneBajoStock() const;
    bool estaCompleto() const;
    static std::size_t tamanioBytes();
};

static_assert(sizeof(Repuesto) == 208,
              "El tamanio de Repuesto debe coincidir exactamente con el struct del Proyecto 2");
static_assert(std::is_trivially_copyable<Repuesto>::value,
              "Repuesto debe ser trivialmente copiable para persistencia binaria");

} // namespace tm_v3

#endif
