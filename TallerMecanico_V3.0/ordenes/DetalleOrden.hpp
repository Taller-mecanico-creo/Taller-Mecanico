#ifndef DETALLE_ORDEN_HPP
#define DETALLE_ORDEN_HPP

#include <cstddef>
#include <type_traits>

namespace tm_v3 {

class DetalleOrden {
private:
    int idRepuesto;
    int cantidad;
    float precioUnitario;

public:
    DetalleOrden();
    DetalleOrden(int idRepuesto, int cantidad, float precioUnitario);

    int getIdRepuesto() const;
    int getCantidad() const;
    float getPrecioUnitario() const;
    float getSubtotal() const;

    bool setCantidad(int nuevaCantidad);
    bool setPrecioUnitario(float nuevoPrecio);

    bool estaValido() const;
    static std::size_t tamanioBytes();
};

static_assert(sizeof(DetalleOrden) == 12,
              "DetalleOrden debe medir exactamente 12 bytes");
static_assert(std::is_trivially_copyable<DetalleOrden>::value,
              "DetalleOrden debe ser trivialmente copiable");

} // namespace tm_v3

#endif