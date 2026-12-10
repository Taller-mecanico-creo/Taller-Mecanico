// vehiculos/Vehiculo.cpp
#include "Vehiculo.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"

namespace tm_v3 {

Vehiculo::Vehiculo()
    : id(0),
      anio(0),
      kilometraje(0),
      eliminado(false),
      fechaCreacion(0),
      fechaUltimaModificacion(0) {
    placa[0]               = '\0';
    marca[0]               = '\0';
    modelo[0]              = '\0';
    nombrePropietario[0]   = '\0';
    cedulaPropietario[0]   = '\0';
    telefonoPropietario[0] = '\0';
}

Vehiculo::Vehiculo(const char* nuevaPlaca,
                   const char* nuevaMarca,
                   const char* nuevaModelo,
                   int nuevoAnio,
                   int nuevoKilometraje,
                   const char* nuevaNombrePropietario,
                   const char* nuevaCedulaPropietario,
                   const char* nuevoTelefonoPropietario)
    : Vehiculo() {
    establecerPlacaNormalizada(nuevaPlaca);
    setMarca(nuevaMarca);
    setModelo(nuevaModelo);
    setAnio(nuevoAnio);
    setKilometraje(nuevoKilometraje);
    setNombrePropietario(nuevaNombrePropietario);
    setCedulaPropietario(nuevaCedulaPropietario);
    setTelefonoPropietario(nuevoTelefonoPropietario);
}

int Vehiculo::getId() const { return id; }
const char* Vehiculo::getPlaca() const { return placa; }
const char* Vehiculo::getMarca() const { return marca; }
const char* Vehiculo::getModelo() const { return modelo; }
int Vehiculo::getAnio() const { return anio; }
int Vehiculo::getKilometraje() const { return kilometraje; }
const char* Vehiculo::getNombrePropietario() const { return nombrePropietario; }
const char* Vehiculo::getCedulaPropietario() const { return cedulaPropietario; }
const char* Vehiculo::getTelefonoPropietario() const { return telefonoPropietario; }
bool Vehiculo::isEliminado() const { return eliminado; }
std::time_t Vehiculo::getFechaCreacion() const { return fechaCreacion; }
std::time_t Vehiculo::getFechaUltimaModificacion() const { return fechaUltimaModificacion; }

bool Vehiculo::setMarca(const char* nuevaMarca) {
    if (!Validaciones::textoNoVacio(nuevaMarca)) return false;
    Formatos::copiarCadenaSegura(marca, sizeof(marca), nuevaMarca);
    return true;
}

bool Vehiculo::setModelo(const char* nuevoModelo) {
    if (!Validaciones::textoNoVacio(nuevoModelo)) return false;
    Formatos::copiarCadenaSegura(modelo, sizeof(modelo), nuevoModelo);
    return true;
}

bool Vehiculo::setAnio(int nuevoAnio) {
    if (nuevoAnio < 1950 || nuevoAnio > 2027) return false;
    anio = nuevoAnio;
    return true;
}

bool Vehiculo::setKilometraje(int nuevoKilometraje) {
    if (nuevoKilometraje < 0 || nuevoKilometraje < kilometraje) return false;
    kilometraje = nuevoKilometraje;
    return true;
}

bool Vehiculo::setNombrePropietario(const char* nuevoNombre) {
    if (!Validaciones::textoNoVacio(nuevoNombre)) return false;
    Formatos::copiarCadenaSegura(nombrePropietario, sizeof(nombrePropietario), nuevoNombre);
    return true;
}

bool Vehiculo::setCedulaPropietario(const char* nuevaCedula) {
    if (!Validaciones::validarCedula(nuevaCedula)) return false;
    Formatos::copiarCadenaSegura(cedulaPropietario, sizeof(cedulaPropietario), nuevaCedula);
    return true;
}

bool Vehiculo::setTelefonoPropietario(const char* nuevoTelefono) {
    if (!Validaciones::textoNoVacio(nuevoTelefono)) return false;
    Formatos::copiarCadenaSegura(telefonoPropietario, sizeof(telefonoPropietario), nuevoTelefono);
    return true;
}

bool Vehiculo::establecerPlacaNormalizada(const char* placaNorm) {
    if (Validaciones::textoNoVacio(placa)) return false; // Solo se asigna una vez al crear
    if (!Validaciones::validarPlaca(placaNorm)) return false;
    Formatos::copiarCadenaSegura(placa, sizeof(placa), placaNorm);
    return true;
}

bool Vehiculo::estaCompleto() const {
    return Validaciones::validarPlaca(placa) &&
           Validaciones::textoNoVacio(marca) &&
           Validaciones::textoNoVacio(modelo) &&
           (anio >= 1950 && anio <= 2027) &&
           (kilometraje >= 0) &&
           Validaciones::textoNoVacio(nombrePropietario) &&
           Validaciones::validarCedula(cedulaPropietario) &&
           Validaciones::textoNoVacio(telefonoPropietario);
}

std::size_t Vehiculo::tamanioBytes() {
    return sizeof(Vehiculo);
}

void Vehiculo::setId(int nuevoId) { id = nuevoId; }
void Vehiculo::setEliminado(bool estado) { eliminado = estado; }
void Vehiculo::setFechaCreacion(std::time_t fecha) { fechaCreacion = fecha; }
void Vehiculo::setFechaUltimaModificacion(std::time_t fecha) { fechaUltimaModificacion = fecha; }

} // namespace tm_v3