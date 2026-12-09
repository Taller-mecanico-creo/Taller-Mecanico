#include "Vehiculo.hpp"
#include <cstring>
#include <ctime>

namespace {
void copiarTextoSeguro(char* destino, std::size_t tamDestino, const char* origen) {
    if (destino == nullptr || tamDestino == 0) {
        return;
    }
    destino[0] = '\0';
    if (origen == nullptr) {
        return;
    }
    std::strncpy(destino, origen, tamDestino - 1);
    destino[tamDestino - 1] = '\0';
}

bool tieneTexto(const char* texto) {
    return texto != nullptr && texto[0] != '\0';
}
} // namespace

Vehiculo::Vehiculo()
    : id(0),
      anio(0),
      kilometraje(0),
      eliminado(false),
      fechaCreacion(std::time(nullptr)),
      fechaUltimaModificacion(0) {
    placa[0] = '\0';
    marca[0] = '\0';
    modelo[0] = '\0';
    nombrePropietario[0] = '\0';
    cedulaPropietario[0] = '\0';
    telefonoPropietario[0] = '\0';
}

Vehiculo::Vehiculo(const char* nuevaPlaca,
                   const char* nuevaMarca,
                   const char* nuevoModelo,
                   int nuevoAnio,
                   int nuevoKilometraje,
                   const char* nuevoNombrePropietario,
                   const char* nuevaCedulaPropietario,
                   const char* nuevoTelefonoPropietario)
    : Vehiculo() {
    establecerPlacaNormalizada(nuevaPlaca);
    setMarca(nuevaMarca);
    setModelo(nuevoModelo);
    setAnio(nuevoAnio);
    setKilometraje(nuevoKilometraje);
    setNombrePropietario(nuevoNombrePropietario);
    setCedulaPropietario(nuevaCedulaPropietario);
    setTelefonoPropietario(nuevoTelefonoPropietario);
}

int Vehiculo::getId() const {
    return id;
}

const char* Vehiculo::getPlaca() const {
    return placa;
}

const char* Vehiculo::getMarca() const {
    return marca;
}

const char* Vehiculo::getModelo() const {
    return modelo;
}

int Vehiculo::getAnio() const {
    return anio;
}

int Vehiculo::getKilometraje() const {
    return kilometraje;
}

const char* Vehiculo::getNombrePropietario() const {
    return nombrePropietario;
}

const char* Vehiculo::getCedulaPropietario() const {
    return cedulaPropietario;
}

const char* Vehiculo::getTelefonoPropietario() const {
    return telefonoPropietario;
}

bool Vehiculo::isEliminado() const {
    return eliminado;
}

std::time_t Vehiculo::getFechaCreacion() const {
    return fechaCreacion;
}

std::time_t Vehiculo::getFechaUltimaModificacion() const {
    return fechaUltimaModificacion;
}

bool Vehiculo::setMarca(const char* nuevaMarca) {
    if (!tieneTexto(nuevaMarca)) {
        return false;
    }
    copiarTextoSeguro(marca, sizeof(marca), nuevaMarca);
    return true;
}

bool Vehiculo::setModelo(const char* nuevoModelo) {
    if (!tieneTexto(nuevoModelo)) {
        return false;
    }
    copiarTextoSeguro(modelo, sizeof(modelo), nuevoModelo);
    return true;
}

bool Vehiculo::setAnio(int nuevoAnio) {
    if (nuevoAnio < 1950 || nuevoAnio > 2027) {
        return false;
    }
    anio = nuevoAnio;
    return true;
}

bool Vehiculo::setKilometraje(int nuevoKilometraje) {
    if (nuevoKilometraje < 0) {
        return false;
    }
    kilometraje = nuevoKilometraje;
    return true;
}

bool Vehiculo::setNombrePropietario(const char* nuevoNombre) {
    if (!tieneTexto(nuevoNombre)) {
        return false;
    }
    copiarTextoSeguro(nombrePropietario, sizeof(nombrePropietario), nuevoNombre);
    return true;
}

bool Vehiculo::setCedulaPropietario(const char* nuevaCedula) {
    if (!tieneTexto(nuevaCedula)) {
        return false;
    }
    copiarTextoSeguro(cedulaPropietario, sizeof(cedulaPropietario), nuevaCedula);
    return true;
}

bool Vehiculo::setTelefonoPropietario(const char* nuevoTelefono) {
    if (!tieneTexto(nuevoTelefono)) {
        return false;
    }
    copiarTextoSeguro(telefonoPropietario, sizeof(telefonoPropietario), nuevoTelefono);
    return true;
}

bool Vehiculo::estaCompleto() const {
    return tieneTexto(placa) &&
           tieneTexto(marca) &&
           tieneTexto(modelo) &&
           (anio >= 1950 && anio <= 2027) &&
           (kilometraje >= 0) &&
           tieneTexto(nombrePropietario) &&
           tieneTexto(cedulaPropietario) &&
           tieneTexto(telefonoPropietario);
}

std::size_t Vehiculo::tamanioBytes() {
    return sizeof(Vehiculo);
}

void Vehiculo::setId(int nuevoId) {
    id = nuevoId;
}

void Vehiculo::setEliminado(bool estado) {
    eliminado = estado;
}

void Vehiculo::setFechaCreacion(std::time_t fecha) {
    fechaCreacion = fecha;
}

void Vehiculo::setFechaUltimaModificacion(std::time_t fecha) {
    fechaUltimaModificacion = fecha;
}

void Vehiculo::establecerPlacaNormalizada(const char* placaNorm) {
    copiarTextoSeguro(placa, sizeof(placa), placaNorm);
}