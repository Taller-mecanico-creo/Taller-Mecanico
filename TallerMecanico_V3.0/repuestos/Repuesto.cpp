#include "Repuesto.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"

namespace tm_v3 {

Repuesto::Repuesto()
    : id(0), precio(0.0f), stock(0), stockMinimo(0),
      eliminado(false), fechaCreacion(0), fechaUltimaModificacion(0) {
    codigo[0] = '\0';
    nombre[0] = '\0';
    marca[0]  = '\0';
}

Repuesto::Repuesto(const char* pCodigo, const char* pNombre, const char* pMarca,
                   float pPrecio, int pStock, int pStockMinimo)
    : Repuesto() {
    setCodigo(pCodigo);
    setNombre(pNombre);
    setMarca(pMarca);
    setPrecio(pPrecio);
    setStock(pStock);
    setStockMinimo(pStockMinimo);
}

void Repuesto::setId(int nuevoId) { id = nuevoId; }
void Repuesto::setEliminado(bool estado) { eliminado = estado; }
void Repuesto::setFechaCreacion(std::time_t fecha) { fechaCreacion = fecha; }
void Repuesto::setFechaUltimaModificacion(std::time_t fecha) { fechaUltimaModificacion = fecha; }

int Repuesto::getId() const { return id; }
const char* Repuesto::getCodigo() const { return codigo; }
const char* Repuesto::getNombre() const { return nombre; }
const char* Repuesto::getMarca() const { return marca; }
float Repuesto::getPrecio() const { return precio; }
int Repuesto::getStock() const { return stock; }
int Repuesto::getStockMinimo() const { return stockMinimo; }
bool Repuesto::isEliminado() const { return eliminado; }
std::time_t Repuesto::getFechaCreacion() const { return fechaCreacion; }
std::time_t Repuesto::getFechaUltimaModificacion() const { return fechaUltimaModificacion; }

bool Repuesto::setCodigo(const char* nuevoCodigo) {
    if (!Validaciones::textoNoVacio(nuevoCodigo)) return false;
    Formatos::copiarCadenaSegura(codigo, sizeof(codigo), nuevoCodigo);
    return true;
}

bool Repuesto::setNombre(const char* nuevoNombre) {
    if (!Validaciones::textoNoVacio(nuevoNombre)) return false;
    Formatos::copiarCadenaSegura(nombre, sizeof(nombre), nuevoNombre);
    return true;
}

bool Repuesto::setMarca(const char* nuevaMarca) {
    if (!Validaciones::textoNoVacio(nuevaMarca)) return false;
    Formatos::copiarCadenaSegura(marca, sizeof(marca), nuevaMarca);
    return true;
}

bool Repuesto::setPrecio(float nuevoPrecio) {
    if (nuevoPrecio <= 0.0f) return false;
    precio = nuevoPrecio;
    return true;
}

bool Repuesto::setStock(int nuevoStock) {
    if (nuevoStock < 0) return false;
    stock = nuevoStock;
    return true;
}

bool Repuesto::setStockMinimo(int nuevoStockMinimo) {
    if (nuevoStockMinimo < 0) return false;
    stockMinimo = nuevoStockMinimo;
    return true;
}

bool Repuesto::tieneBajoStock() const {
    return stock <= stockMinimo;
}

bool Repuesto::estaCompleto() const {
    return Validaciones::textoNoVacio(codigo) &&
           Validaciones::textoNoVacio(nombre) &&
           Validaciones::textoNoVacio(marca) &&
           (precio > 0.0f) &&
           (stock >= 0) &&
           (stockMinimo >= 0);
}

std::size_t Repuesto::tamanioBytes() {
    return sizeof(Repuesto);
}

} // namespace tm_v3