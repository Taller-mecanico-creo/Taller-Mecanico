#include "Mecanico.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"

namespace tm_v3 {

Mecanico::Mecanico()
    : id(0),
      eliminado(false),
      fechaCreacion(0),
      fechaUltimaModificacion(0) {
    nombre[0]       = '\0';
    cedula[0]       = '\0';
    especialidad[0] = '\0';
    fechaIngreso[0] = '\0';
}

Mecanico::Mecanico(const char* pNombre,
                   const char* pCedula,
                   const char* pEspecialidad,
                   const char* pFechaIngreso)
    : Mecanico() {
    setNombre(pNombre);
    setCedula(pCedula);
    setEspecialidad(pEspecialidad);
    setFechaIngreso(pFechaIngreso);
}

void Mecanico::setId(int nuevoId) { id = nuevoId; }
void Mecanico::setEliminado(bool estado) { eliminado = estado; }
void Mecanico::setFechaCreacion(std::time_t fecha) { fechaCreacion = fecha; }
void Mecanico::setFechaUltimaModificacion(std::time_t fecha) { fechaUltimaModificacion = fecha; }

int Mecanico::getId() const { return id; }
const char* Mecanico::getNombre() const { return nombre; }
const char* Mecanico::getCedula() const { return cedula; }
const char* Mecanico::getEspecialidad() const { return especialidad; }
const char* Mecanico::getFechaIngreso() const { return fechaIngreso; }
bool Mecanico::isEliminado() const { return eliminado; }
std::time_t Mecanico::getFechaCreacion() const { return fechaCreacion; }
std::time_t Mecanico::getFechaUltimaModificacion() const { return fechaUltimaModificacion; }

bool Mecanico::setNombre(const char* nuevoNombre) {
    if (!Validaciones::textoNoVacio(nuevoNombre)) return false;
    Formatos::copiarCadenaSegura(nombre, sizeof(nombre), nuevoNombre);
    return true;
}

bool Mecanico::setCedula(const char* nuevaCedula) {
    if (!Validaciones::validarCedula(nuevaCedula)) return false;
    Formatos::copiarCadenaSegura(cedula, sizeof(cedula), nuevaCedula);
    return true;
}

bool Mecanico::setEspecialidad(const char* nuevaEspecialidad) {
    if (!Validaciones::validarEspecialidad(nuevaEspecialidad)) return false;
    Formatos::copiarCadenaSegura(especialidad, sizeof(especialidad), nuevaEspecialidad);
    return true;
}

bool Mecanico::setFechaIngreso(const char* nuevaFechaIngreso) {
    if (!Validaciones::validarFecha(nuevaFechaIngreso)) return false;
    Formatos::copiarCadenaSegura(fechaIngreso, sizeof(fechaIngreso), nuevaFechaIngreso);
    return true;
}

bool Mecanico::estaCompleto() const {
    return Validaciones::textoNoVacio(nombre) &&
           Validaciones::validarCedula(cedula) &&
           Validaciones::validarEspecialidad(especialidad) &&
           Validaciones::validarFecha(fechaIngreso);
}

std::size_t Mecanico::tamanioBytes() {
    return sizeof(Mecanico);
}

} // namespace tm_v3