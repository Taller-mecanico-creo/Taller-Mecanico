#include "DetalleOrden.hpp"

namespace tm_v3 {

DetalleOrden::DetalleOrden()
    : idRepuesto(0), cantidad(0), precioUnitario(0.0f) {}

DetalleOrden::DetalleOrden(int pIdRepuesto, int pCantidad, float pPrecioUnitario)
    : idRepuesto(0), cantidad(0), precioUnitario(0.0f) {
    if (pIdRepuesto > 0 && pCantidad > 0 && pPrecioUnitario > 0.0f) {
        idRepuesto = pIdRepuesto;
        cantidad = pCantidad;
        precioUnitario = pPrecioUnitario;
    }
}

int DetalleOrden::getIdRepuesto() const { return idRepuesto; }
int DetalleOrden::getCantidad() const { return cantidad; }
float DetalleOrden::getPrecioUnitario() const { return precioUnitario; }
float DetalleOrden::getSubtotal() const {
    return static_cast<float>(cantidad) * precioUnitario;
}

bool DetalleOrden::setCantidad(int nuevaCantidad) {
    if (nuevaCantidad <= 0) return false;
    cantidad = nuevaCantidad;
    return true;
}

bool DetalleOrden::setPrecioUnitario(float nuevoPrecio) {
    if (nuevoPrecio <= 0.0f) return false;
    precioUnitario = nuevoPrecio;
    return true;
}

bool DetalleOrden::estaValido() const {
    return idRepuesto > 0 && cantidad > 0 && precioUnitario > 0.0f;
}

std::size_t DetalleOrden::tamanioBytes() {
    return sizeof(DetalleOrden);
}

} // namespace tm_v3