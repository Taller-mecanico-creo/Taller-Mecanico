#include "Taller.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"

namespace tm_v3 {

Taller::Taller() : fechaCreacion(0), fechaUltimaModificacion(0) {
    nombre[0]    = '\0';
    rif[0]       = '\0';
    direccion[0] = '\0';
    telefono[0]  = '\0';
}

Taller::Taller(const char* pNombre, const char* pRif, const char* pDireccion, const char* pTelefono)
    : Taller() {
    setNombre(pNombre);
    setRif(pRif);
    setDireccion(pDireccion);
    setTelefono(pTelefono);
}

void Taller::setFechaCreacion(std::time_t fecha) { fechaCreacion = fecha; }
void Taller::setFechaUltimaModificacion(std::time_t fecha) { fechaUltimaModificacion = fecha; }

const char* Taller::getNombre() const { return nombre; }
const char* Taller::getRif() const { return rif; }
const char* Taller::getDireccion() const { return direccion; }
const char* Taller::getTelefono() const { return telefono; }
std::time_t Taller::getFechaCreacion() const { return fechaCreacion; }
std::time_t Taller::getFechaUltimaModificacion() const { return fechaUltimaModificacion; }

bool Taller::setNombre(const char* nuevoNombre) {
    if (!Validaciones::textoNoVacio(nuevoNombre)) return false;
    Formatos::copiarCadenaSegura(nombre, sizeof(nombre), nuevoNombre);
    return true;
}

bool Taller::setRif(const char* nuevoRif) {
    if (!Validaciones::textoNoVacio(nuevoRif)) return false;
    Formatos::copiarCadenaSegura(rif, sizeof(rif), nuevoRif);
    return true;
}

bool Taller::setDireccion(const char* nuevaDireccion) {
    if (!Validaciones::textoNoVacio(nuevaDireccion)) return false;
    Formatos::copiarCadenaSegura(direccion, sizeof(direccion), nuevaDireccion);
    return true;
}

bool Taller::setTelefono(const char* nuevoTelefono) {
    if (!Validaciones::textoNoVacio(nuevoTelefono)) return false;
    Formatos::copiarCadenaSegura(telefono, sizeof(telefono), nuevoTelefono);
    return true;
}

bool Taller::estaCompleto() const {
    return Validaciones::textoNoVacio(nombre) &&
           Validaciones::textoNoVacio(rif) &&
           Validaciones::textoNoVacio(direccion) &&
           Validaciones::textoNoVacio(telefono);
}

std::size_t Taller::tamanioBytes() {
    return sizeof(Taller);
}

} // namespace tm_v3