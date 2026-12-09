#include <cassert>
#include <cstring>
#include <iostream>
#include "../vehiculos/Vehiculo.hpp"

int main() {
    // 1. Constructor por defecto y estado incompleto
    Vehiculo vPorDefecto;
    assert(vPorDefecto.getId() == 0);
    assert(std::strcmp(vPorDefecto.getPlaca(), "") == 0);
    assert(std::strcmp(vPorDefecto.getMarca(), "") == 0);
    assert(std::strcmp(vPorDefecto.getModelo(), "") == 0);
    assert(vPorDefecto.getAnio() == 0);
    assert(vPorDefecto.getKilometraje() == 0);
    assert(std::strcmp(vPorDefecto.getNombrePropietario(), "") == 0);
    assert(std::strcmp(vPorDefecto.getCedulaPropietario(), "") == 0);
    assert(std::strcmp(vPorDefecto.getTelefonoPropietario(), "") == 0);
    assert(!vPorDefecto.isEliminado());
    assert(!vPorDefecto.estaCompleto());

    // 2. Constructor parametrizado con datos válidos
    Vehiculo auto1("ABC-123",
                   "Toyota",
                   "Corolla",
                   2018,
                   85400,
                   "Carlos Mendoza",
                   "V-12345678",
                   "0414-0000000");
    auto1.setId(1);
    assert(auto1.getId() == 1);
    assert(std::strcmp(auto1.getPlaca(), "ABC-123") == 0);
    assert(std::strcmp(auto1.getMarca(), "Toyota") == 0);
    assert(std::strcmp(auto1.getModelo(), "Corolla") == 0);
    assert(auto1.getAnio() == 2018);
    assert(auto1.getKilometraje() == 85400);
    assert(std::strcmp(auto1.getNombrePropietario(), "Carlos Mendoza") == 0);
    assert(std::strcmp(auto1.getCedulaPropietario(), "V-12345678") == 0);
    assert(std::strcmp(auto1.getTelefonoPropietario(), "0414-0000000") == 0);
    assert(auto1.estaCompleto());

    // 3. Validaciones en setters (casos inválidos deben retornar false y no alterar el dato)
    assert(!auto1.setAnio(1800));
    assert(auto1.getAnio() == 2018);

    assert(!auto1.setKilometraje(-50));
    assert(auto1.getKilometraje() == 85400);

    assert(!auto1.setMarca(""));
    assert(std::strcmp(auto1.getMarca(), "Toyota") == 0);

    // Actualizaciones válidas
    assert(auto1.setKilometraje(86000));
    assert(auto1.getKilometraje() == 86000);

    auto1.establecerPlacaNormalizada("XYZ-789");
    assert(std::strcmp(auto1.getPlaca(), "XYZ-789") == 0);

    auto1.setEliminado(true);
    assert(auto1.isEliminado());

    // 4. Tamaño estático y trivialmente copiable (288 bytes)
    assert(Vehiculo::tamanioBytes() == sizeof(Vehiculo));
    assert(Vehiculo::tamanioBytes() == 288);

    Vehiculo copiaBinaria;
    std::memcpy(&copiaBinaria, &auto1, sizeof(Vehiculo));
    assert(copiaBinaria.getId() == auto1.getId());
    assert(std::strcmp(copiaBinaria.getPlaca(), auto1.getPlaca()) == 0);
    assert(copiaBinaria.isEliminado() == auto1.isEliminado());

    std::cout << "Todas las pruebas de Vehiculo pasaron correctamente. "
              << "Tamano: " << Vehiculo::tamanioBytes() << " bytes.\n";
    return 0;
}