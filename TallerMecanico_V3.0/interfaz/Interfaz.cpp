#include "Interfaz.hpp"
#include "../persistencia/GestorArchivos.hpp"
#include "../taller/OperacionesTaller.hpp"
#include "../vehiculos/OperacionesVehiculos.hpp"
#include "../mecanicos/OperacionesMecanicos.hpp"
#include "../repuestos/OperacionesRepuestos.hpp"
#include "../ordenes/OperacionesOrdenes.hpp"
#include "../ordenes/Reportes.hpp"
#include "../utilidades/Validaciones.hpp"
#include "../utilidades/Formatos.hpp"
#include <cstdio>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>

namespace tm_v3 {

void Interfaz::limpiarBuffer() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void Interfaz::pausar() {
    std::cout << "\nPresione ENTER para continuar...";
    std::cin.get();
}

void Interfaz::leerCadena(const char* etiqueta, char* destino, int tamMaximo) {
    while (true) {
        std::cout << etiqueta;
        if (std::cin.getline(destino, tamMaximo)) {
            return;
        }
        std::cout << "  [!] Texto demasiado largo (maximo " << (tamMaximo - 1) << " caracteres). Intente de nuevo.\n";
        limpiarBuffer();
    }
}

int Interfaz::leerEntero(const char* etiqueta) {
    int valor = 0;
    while (true) {
        std::cout << etiqueta;
        if (std::cin >> valor) {
            limpiarBuffer();
            return valor;
        }
        std::cout << "  [!] Entrada invalida. Ingrese un numero entero.\n";
        limpiarBuffer();
    }
}

float Interfaz::leerFlotante(const char* etiqueta) {
    float valor = 0.0f;
    while (true) {
        std::cout << etiqueta;
        if (std::cin >> valor) {
            limpiarBuffer();
            return valor;
        }
        std::cout << "  [!] Entrada invalida. Ingrese un monto numerico.\n";
        limpiarBuffer();
    }
}

bool Interfaz::leerConfirmacion(const char* pregunta) {
    char resp[10];
    while (true) {
        std::cout << pregunta << " (S/N): ";
        if (std::cin.getline(resp, sizeof(resp))) {
            if (resp[0] == 'S' || resp[0] == 's') return true;
            if (resp[0] == 'N' || resp[0] == 'n') return false;
        } else {
            limpiarBuffer();
        }
        std::cout << "  [!] Responda S o N.\n";
    }
}

void Interfaz::imprimirCodigoError(CodigoResultado res) {
    switch (res) {
        case CodigoResultado::OK:
            std::cout << "  [OK] Operacion realizada con exito.\n"; break;
        case CodigoResultado::ERROR_ARCHIVO:
            std::cout << "  [ERROR] No se pudo acceder o escribir en el archivo binario.\n"; break;
        case CodigoResultado::NO_EXISTE:
            std::cout << "  [ERROR] El registro solicitado no existe.\n"; break;
        case CodigoResultado::ELIMINADO:
            std::cout << "  [ERROR] El registro fue eliminado o dado de baja previamente.\n"; break;
        case CodigoResultado::DUPLICADO:
            std::cout << "  [ERROR] Ya existe un registro activo con ese identificador unico.\n"; break;
        case CodigoResultado::DATOS_INVALIDOS:
            std::cout << "  [ERROR] Datos invalidos o formato incorrecto.\n"; break;
        case CodigoResultado::TIENE_RELACIONES:
            std::cout << "  [ERROR] No se puede eliminar/dar de baja porque tiene ordenes asociadas.\n"; break;
        case CodigoResultado::VEHICULO_NO_EXISTE:
            std::cout << "  [ERROR] El vehiculo indicado no existe.\n"; break;
        case CodigoResultado::VEHICULO_ELIMINADO:
            std::cout << "  [ERROR] El vehiculo indicado esta eliminado.\n"; break;
        case CodigoResultado::MECANICO_NO_EXISTE:
            std::cout << "  [ERROR] El mecanico indicado no existe.\n"; break;
        case CodigoResultado::MECANICO_DE_BAJA:
            std::cout << "  [ERROR] El mecanico indicado esta dado de baja.\n"; break;
        case CodigoResultado::REPUESTO_NO_EXISTE:
            std::cout << "  [ERROR] El repuesto indicado no existe.\n"; break;
        case CodigoResultado::REPUESTO_ELIMINADO:
            std::cout << "  [ERROR] El repuesto indicado esta eliminado.\n"; break;
        case CodigoResultado::ORDEN_YA_ABIERTA:
            std::cout << "  [ERROR] Este vehiculo ya tiene una orden de servicio ABIERTA.\n"; break;
        case CodigoResultado::LIMITE_ORDENES_MECANICO:
            std::cout << "  [ERROR] El mecanico alcanzo el maximo de 5 ordenes abiertas simultaneas.\n"; break;
        case CodigoResultado::KM_MENOR:
            std::cout << "  [ERROR] El kilometraje de ingreso no puede ser menor al registrado en el vehiculo.\n"; break;
        case CodigoResultado::ORDEN_NO_ABIERTA:
            std::cout << "  [ERROR] La orden no esta ABIERTA (ya fue cerrada o anulada).\n"; break;
        case CodigoResultado::ORDEN_YA_ANULADA:
            std::cout << "  [ERROR] La orden ya se encuentra ANULADA.\n"; break;
        case CodigoResultado::STOCK_INSUFICIENTE:
            std::cout << "  [ERROR] Stock insuficiente en inventario para este repuesto.\n"; break;
        case CodigoResultado::LIMITE_DETALLES:
            std::cout << "  [ERROR] Se alcanzo el limite maximo de " << MAX_DETALLES_ORDEN << " repuestos por orden.\n"; break;
        case CodigoResultado::DETALLE_VACIO_SIN_MANO_OBRA:
            std::cout << "  [ERROR] No se puede cerrar una orden sin repuestos y con mano de obra en 0.\n"; break;
    }
}

void Interfaz::mostrarFichaVehiculo(const Vehiculo& v) {
    char fechaBuf[25];
    Formatos::formatearFechaTimeT(v.getFechaCreacion(), fechaBuf, sizeof(fechaBuf));
    std::cout << "  ID: " << v.getId() << " | Placa: " << v.getPlaca()
              << " | " << v.getMarca() << " " << v.getModelo() << " (" << v.getAnio() << ")"
              << " | Km: " << v.getKilometraje() << "\n"
              << "     Propietario: " << v.getNombrePropietario()
              << " | CI: " << v.getCedulaPropietario()
              << " | Tel: " << v.getTelefonoPropietario()
              << " | Reg: " << fechaBuf << "\n";
}

void Interfaz::mostrarFichaMecanico(const Mecanico& m) {
    int abiertas = OperacionesOrdenes::contarOrdenesAbiertasPorMecanico(m.getId());
    std::cout << "  ID: " << m.getId()
              << " | " << m.getNombre()
              << " | CI: " << m.getCedula()
              << " | Esp: " << m.getEspecialidad()
              << " | Ingreso: " << m.getFechaIngreso()
              << " | Estado: " << (m.isEliminado() ? "BAJA" : "ACTIVO")
              << " | Ordenes abiertas: " << abiertas << "\n";
}

void Interfaz::mostrarFichaRepuesto(const Repuesto& r) {
    std::cout << "  ID: " << r.getId()
              << " | Cod: " << r.getCodigo()
              << " | " << r.getNombre() << " (" << r.getMarca() << ")"
              << " | Precio: $" << std::fixed << std::setprecision(2) << r.getPrecio()
              << " | Stock: " << r.getStock() << " (Min: " << r.getStockMinimo() << ")";
    if (r.tieneBajoStock()) std::cout << " [BAJO STOCK]";
    std::cout << "\n";
}

void Interfaz::mostrarFichaOrden(const OrdenServicio& o) {
    std::cout << "  Orden #" << o.getId()
              << " | Estado: " << o.getEstado()
              << " | Vehiculo ID: " << o.getIdVehiculo()
              << " | Mecanico ID: " << o.getIdMecanico()
              << " | Km: " << o.getKilometrajeIngreso() << "\n"
              << "     Apertura: " << o.getFechaApertura()
              << " | Cierre: " << (o.getFechaCierre()[0] != '\0' ? o.getFechaCierre() : "N/A") << "\n"
              << "     Falla: " << o.getDescripcionFalla() << "\n"
              << "     Mano de obra: $" << std::fixed << std::setprecision(2) << o.getManoObra()
              << " | Repuestos (" << o.getNumDetalles() << " lineas)"
              << " | TOTAL: $" << o.calcularTotal() << "\n";

    DetalleOrden det;
    for (int i = 0; i < o.getNumDetalles(); ++i) {
        if (o.getDetalle(i, det)) {
            Repuesto r;
            const char* nomRep = (GestorArchivos::leerPorID<Repuesto>(RUTA_REPUESTOS, det.getIdRepuesto(), r) == CodigoResultado::OK)
                                 ? r.getNombre() : "Desconocido";
            std::cout << "       - [Rep ID " << det.getIdRepuesto() << "] " << nomRep
                      << " x" << det.getCantidad()
                      << " @ $" << det.getPrecioUnitario()
                      << " = $" << det.getSubtotal() << "\n";
        }
    }
}

void Interfaz::configurarTallerInicial() {
    std::cout << "\n=== CONFIGURACION INICIAL DEL TALLER ===\n";
    Taller t;
    char buf[200];

    while (true) {
        leerCadena("Nombre del taller: ", buf, 100);
        if (t.setNombre(buf)) break;
        std::cout << "  [!] El nombre no puede estar vacio.\n";
    }
    while (true) {
        leerCadena("RIF (ej. J-12345678-9): ", buf, 20);
        if (t.setRif(buf)) break;
        std::cout << "  [!] El RIF no puede estar vacio.\n";
    }
    while (true) {
        leerCadena("Direccion: ", buf, 200);
        if (t.setDireccion(buf)) break;
        std::cout << "  [!] La direccion no puede estar vacia.\n";
    }
    while (true) {
        leerCadena("Telefono: ", buf, 20);
        if (t.setTelefono(buf)) break;
        std::cout << "  [!] El telefono no puede estar vacio.\n";
    }

    if (OperacionesTaller::guardarTaller(t)) {
        std::cout << "  [OK] Datos del taller guardados correctamente.\n";
    } else {
        std::cout << "  [ERROR] No se pudo guardar taller.bin.\n";
    }
}

void Interfaz::menuTaller() {
    int op = -1;
    while (op != 0) {
        std::cout << "\n--- GESTION DEL TALLER ---\n"
                  << "1. Ver datos del taller\n"
                  << "2. Actualizar datos del taller\n"
                  << "0. Volver\n";
        op = leerEntero("Opcion: ");

        if (op == 1) {
            Taller t;
            if (OperacionesTaller::leerTaller(t)) {
                char fMod[25];
                Formatos::formatearFechaTimeT(t.getFechaUltimaModificacion(), fMod, sizeof(fMod));
                std::cout << "\n  Nombre   : " << t.getNombre()
                          << "\n  RIF      : " << t.getRif()
                          << "\n  Direccion: " << t.getDireccion()
                          << "\n  Telefono : " << t.getTelefono()
                          << "\n  Ult. Mod : " << fMod << "\n";
            } else {
                std::cout << "  [ERROR] No se pudo leer taller.bin.\n";
            }
            pausar();
        } else if (op == 2) {
            configurarTallerInicial();
            pausar();
        }
    }
}

void Interfaz::menuVehiculos() {
    int op = -1;
    while (op != 0) {
        std::cout << "\n--- GESTION DE VEHICULOS ---\n"
                  << "1. Registrar vehiculo\n"
                  << "2. Buscar por ID\n"
                  << "3. Buscar por placa\n"
                  << "4. Buscar por propietario\n"
                  << "5. Listar vehiculos activos\n"
                  << "6. Actualizar datos de vehiculo\n"
                  << "7. Eliminar vehiculo\n"
                  << "0. Volver\n";
        op = leerEntero("Opcion: ");

        if (op == 1) {
            char placa[10], marca[50], modelo[50], prop[100], ced[20], tel[20];
            leerCadena("Placa (6-7 alfanumericos, o 'cancelar'): ", placa, sizeof(placa));
            if (Validaciones::esCancelar(placa)) continue;

            leerCadena("Marca: ", marca, sizeof(marca));
            leerCadena("Modelo: ", modelo, sizeof(modelo));
            int anio = leerEntero("Anio (1950-2027): ");
            int km   = leerEntero("Kilometraje inicial: ");
            leerCadena("Nombre propietario: ", prop, sizeof(prop));
            leerCadena("Cedula propietario (ej. V-12345678): ", ced, sizeof(ced));
            leerCadena("Telefono propietario: ", tel, sizeof(tel));

            Vehiculo v(placa, marca, modelo, anio, km, prop, ced, tel);
            int idNuevo = 0;
            CodigoResultado res = OperacionesVehiculos::agregar(v, idNuevo);
            if (res == CodigoResultado::OK) {
                std::cout << "  [OK] Vehiculo registrado con ID: " << idNuevo << "\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 2) {
            int id = leerEntero("ID del vehiculo: ");
            Vehiculo v;
            CodigoResultado res = OperacionesVehiculos::buscarPorID(id, v);
            if (res == CodigoResultado::OK) mostrarFichaVehiculo(v);
            else imprimirCodigoError(res);
            pausar();
        } else if (op == 3) {
            char placa[10];
            leerCadena("Placa a buscar: ", placa, sizeof(placa));
            Vehiculo v;
            CodigoResultado res = OperacionesVehiculos::buscarPorPlaca(placa, v);
            if (res == CodigoResultado::OK) mostrarFichaVehiculo(v);
            else imprimirCodigoError(res);
            pausar();
        } else if (op == 4) {
            char sub[100];
            leerCadena("Nombre (o parte) del propietario: ", sub, sizeof(sub));
            Vehiculo lista[MAX_RESULTADOS];
            int cant = 0;
            bool hayMas = false;
            CodigoResultado res = OperacionesVehiculos::buscarPorPropietario(sub, lista, cant, hayMas);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) mostrarFichaVehiculo(lista[i]);
                if (hayMas) std::cout << "  [!] Mostrando primeros " << MAX_RESULTADOS << " resultados.\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 5) {
            Vehiculo lista[MAX_RESULTADOS];
            int cant = 0;
            bool hayMas = false;
            CodigoResultado res = OperacionesVehiculos::listarActivos(lista, cant, hayMas);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) mostrarFichaVehiculo(lista[i]);
                if (hayMas) std::cout << "  [!] Mostrando primeros " << MAX_RESULTADOS << " resultados.\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 6) {
            int id = leerEntero("ID del vehiculo a actualizar: ");
            Vehiculo actual;
            CodigoResultado res = OperacionesVehiculos::buscarPorID(id, actual);
            if (res != CodigoResultado::OK) {
                imprimirCodigoError(res);
                pausar();
                continue;
            }
            mostrarFichaVehiculo(actual);
            char marca[50], modelo[50], prop[100], ced[20], tel[20];
            leerCadena("Nueva marca: ", marca, sizeof(marca));
            leerCadena("Nuevo modelo: ", modelo, sizeof(modelo));
            int anio = leerEntero("Nuevo anio (1950-2027): ");
            leerCadena("Nuevo propietario: ", prop, sizeof(prop));
            leerCadena("Nueva cedula: ", ced, sizeof(ced));
            leerCadena("Nuevo telefono: ", tel, sizeof(tel));

            imprimirCodigoError(OperacionesVehiculos::actualizar(id, marca, modelo, anio, prop, ced, tel));
            pausar();
        } else if (op == 7) {
            int id = leerEntero("ID del vehiculo a eliminar: ");
            Vehiculo v;
            CodigoResultado res = OperacionesVehiculos::buscarPorID(id, v);
            if (res != CodigoResultado::OK) {
                imprimirCodigoError(res);
            } else {
                mostrarFichaVehiculo(v);
                if (leerConfirmacion("Confirma eliminar este vehiculo?")) {
                    imprimirCodigoError(OperacionesVehiculos::eliminar(id));
                }
            }
            pausar();
        }
    }
}

void Interfaz::menuMecanicos() {
    int op = -1;
    while (op != 0) {
        std::cout << "\n--- GESTION DE MECANICOS ---\n"
                  << "1. Registrar mecanico\n"
                  << "2. Buscar por ID\n"
                  << "3. Buscar por cedula\n"
                  << "4. Listar mecanicos\n"
                  << "5. Dar de baja mecanico\n"
                  << "0. Volver\n";
        op = leerEntero("Opcion: ");

        if (op == 1) {
            char nombre[100], cedula[20], esp[20], fecha[11];
            leerCadena("Nombre completo (o 'cancelar'): ", nombre, sizeof(nombre));
            if (Validaciones::esCancelar(nombre)) continue;

            leerCadena("Cedula (ej. V-12345678): ", cedula, sizeof(cedula));
            leerCadena("Especialidad (MOTOR, FRENOS, ELECTRICIDAD, SUSPENSION, GENERAL): ", esp, sizeof(esp));
            leerCadena("Fecha de ingreso (YYYY-MM-DD): ", fecha, sizeof(fecha));

            Mecanico m(nombre, cedula, esp, fecha);
            int idNuevo = 0;
            CodigoResultado res = OperacionesMecanicos::registrar(m, idNuevo);
            if (res == CodigoResultado::OK) {
                std::cout << "  [OK] Mecanico registrado con ID: " << idNuevo << "\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 2) {
            int id = leerEntero("ID del mecanico: ");
            Mecanico m;
            CodigoResultado res = OperacionesMecanicos::obtenerPorID(id, m);
            if (res == CodigoResultado::OK) mostrarFichaMecanico(m);
            else imprimirCodigoError(res);
            pausar();
        } else if (op == 3) {
            char ced[20];
            leerCadena("Cedula: ", ced, sizeof(ced));
            Mecanico m;
            CodigoResultado res = OperacionesMecanicos::buscarPorCedula(ced, m);
            if (res == CodigoResultado::OK) mostrarFichaMecanico(m);
            else imprimirCodigoError(res);
            pausar();
        } else if (op == 4) {
            Mecanico lista[MAX_RESULTADOS];
            int cant = 0;
            bool hayMas = false;
            CodigoResultado res = OperacionesMecanicos::listar(lista, cant, hayMas);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) mostrarFichaMecanico(lista[i]);
                if (hayMas) std::cout << "  [!] Mostrando primeros " << MAX_RESULTADOS << " resultados.\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 5) {
            int id = leerEntero("ID del mecanico a dar de baja: ");
            Mecanico m;
            CodigoResultado res = OperacionesMecanicos::obtenerPorID(id, m);
            if (res != CodigoResultado::OK) {
                imprimirCodigoError(res);
            } else {
                mostrarFichaMecanico(m);
                if (leerConfirmacion("Confirma dar de baja a este mecanico?")) {
                    imprimirCodigoError(OperacionesMecanicos::darDeBaja(id));
                }
            }
            pausar();
        }
    }
}

void Interfaz::menuRepuestos() {
    int op = -1;
    while (op != 0) {
        std::cout << "\n--- INVENTARIO DE REPUESTOS ---\n"
                  << "1. Registrar repuesto\n"
                  << "2. Buscar por ID\n"
                  << "3. Buscar por codigo\n"
                  << "4. Buscar por nombre parcial\n"
                  << "5. Registrar entrada de mercancia (+stock)\n"
                  << "6. Cambiar precio\n"
                  << "7. Listar inventario activo\n"
                  << "8. Alertas de bajo stock\n"
                  << "9. Eliminar repuesto\n"
                  << "0. Volver\n";
        op = leerEntero("Opcion: ");

        if (op == 1) {
            char cod[20], nom[100], marca[50];
            leerCadena("Codigo de parte (o 'cancelar'): ", cod, sizeof(cod));
            if (Validaciones::esCancelar(cod)) continue;

            leerCadena("Nombre del repuesto: ", nom, sizeof(nom));
            leerCadena("Marca: ", marca, sizeof(marca));
            float precio = leerFlotante("Precio unitario ($): ");
            int stock    = leerEntero("Stock inicial: ");
            int minStock = leerEntero("Stock minimo de alerta: ");

            Repuesto r(cod, nom, marca, precio, stock, minStock);
            int idNuevo = 0;
            CodigoResultado res = OperacionesRepuestos::registrar(r, idNuevo);
            if (res == CodigoResultado::OK) {
                std::cout << "  [OK] Repuesto registrado con ID: " << idNuevo << "\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 2) {
            int id = leerEntero("ID del repuesto: ");
            Repuesto r;
            CodigoResultado res = OperacionesRepuestos::buscarPorID(id, r);
            if (res == CodigoResultado::OK) mostrarFichaRepuesto(r);
            else imprimirCodigoError(res);
            pausar();
        } else if (op == 3) {
            char cod[20];
            leerCadena("Codigo: ", cod, sizeof(cod));
            Repuesto r;
            CodigoResultado res = OperacionesRepuestos::buscarPorCodigo(cod, r);
            if (res == CodigoResultado::OK) mostrarFichaRepuesto(r);
            else imprimirCodigoError(res);
            pausar();
        } else if (op == 4) {
            char sub[100];
            leerCadena("Texto a buscar en el nombre: ", sub, sizeof(sub));
            Repuesto lista[MAX_RESULTADOS];
            int cant = 0;
            bool hayMas = false;
            CodigoResultado res = OperacionesRepuestos::buscarPorNombreParcial(sub, lista, cant, hayMas);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) mostrarFichaRepuesto(lista[i]);
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 5) {
            int id   = leerEntero("ID del repuesto: ");
            int cant = leerEntero("Cantidad que ingresa: ");
            int nuevoStock = 0;
            CodigoResultado res = OperacionesRepuestos::registrarEntradaMercancia(id, cant, nuevoStock);
            if (res == CodigoResultado::OK) {
                std::cout << "  [OK] Stock actualizado. Nuevo saldo: " << nuevoStock << "\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 6) {
            int id = leerEntero("ID del repuesto: ");
            float precio = leerFlotante("Nuevo precio ($): ");
            imprimirCodigoError(OperacionesRepuestos::cambiarPrecio(id, precio));
            pausar();
        } else if (op == 7 || op == 8) {
            Repuesto lista[MAX_RESULTADOS];
            int cant = 0;
            bool hayMas = false;
            CodigoResultado res = (op == 7)
                ? OperacionesRepuestos::listarActivos(lista, cant, hayMas)
                : OperacionesRepuestos::listarBajoStock(lista, cant, hayMas);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) mostrarFichaRepuesto(lista[i]);
                if (hayMas) std::cout << "  [!] Mostrando primeros " << MAX_RESULTADOS << " resultados.\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 9) {
            int id = leerEntero("ID del repuesto a eliminar: ");
            Repuesto r;
            CodigoResultado res = OperacionesRepuestos::buscarPorID(id, r);
            if (res != CodigoResultado::OK) {
                imprimirCodigoError(res);
            } else {
                mostrarFichaRepuesto(r);
                if (leerConfirmacion("Confirma eliminar este repuesto?")) {
                    imprimirCodigoError(OperacionesRepuestos::eliminar(id));
                }
            }
            pausar();
        }
    }
}

void Interfaz::menuOrdenes() {
    int op = -1;
    while (op != 0) {
        std::cout << "\n--- ORDENES DE SERVICIO ---\n"
                  << "1. Abrir nueva orden\n"
                  << "2. Consultar orden por ID\n"
                  << "3. Agregar repuesto a orden abierta\n"
                  << "4. Quitar repuesto de orden abierta\n"
                  << "5. Cerrar orden (facturar)\n"
                  << "6. Anular orden\n"
                  << "7. Listar ordenes por estado\n"
                  << "8. Historial de ordenes por vehiculo\n"
                  << "9. Historial de ordenes por mecanico\n"
                  << "0. Volver\n";
        op = leerEntero("Opcion: ");

        if (op == 1) {
            int idVeh = leerEntero("ID del vehiculo: ");
            int idMec = leerEntero("ID del mecanico asignado: ");
            char fecha[11], falla[200];
            leerCadena("Fecha de apertura (YYYY-MM-DD): ", fecha, sizeof(fecha));
            leerCadena("Descripcion de la falla: ", falla, sizeof(falla));
            int km = leerEntero("Kilometraje de ingreso: ");

            int idOrden = 0;
            CodigoResultado res = OperacionesOrdenes::abrirOrden(idVeh, idMec, fecha, falla, km, idOrden);
            if (res == CodigoResultado::OK) {
                std::cout << "  [OK] Orden de servicio #" << idOrden << " abierta correctamente.\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 2) {
            int id = leerEntero("ID de la orden: ");
            OrdenServicio o;
            CodigoResultado res = OperacionesOrdenes::buscarPorID(id, o);
            if (res == CodigoResultado::OK) mostrarFichaOrden(o);
            else imprimirCodigoError(res);
            pausar();
        } else if (op == 3) {
            int idOrd  = leerEntero("ID de la orden abierta: ");
            int idRep  = leerEntero("ID del repuesto: ");
            int cant   = leerEntero("Cantidad: ");
            imprimirCodigoError(OperacionesOrdenes::agregarRepuesto(idOrd, idRep, cant));
            pausar();
        } else if (op == 4) {
            int idOrd = leerEntero("ID de la orden abierta: ");
            int idRep = leerEntero("ID del repuesto a quitar: ");
            imprimirCodigoError(OperacionesOrdenes::quitarRepuesto(idOrd, idRep));
            pausar();
        } else if (op == 5) {
            int idOrd = leerEntero("ID de la orden a cerrar: ");
            OrdenServicio o;
            CodigoResultado res = OperacionesOrdenes::buscarPorID(idOrd, o);
            if (res != CodigoResultado::OK) {
                imprimirCodigoError(res);
                pausar();
                continue;
            }
            mostrarFichaOrden(o);
            float mo = leerFlotante("Monto mano de obra ($): ");
            char fechaCierre[11];
            leerCadena("Fecha de cierre (YYYY-MM-DD): ", fechaCierre, sizeof(fechaCierre));
            imprimirCodigoError(OperacionesOrdenes::cerrarOrden(idOrd, mo, fechaCierre));
            pausar();
        } else if (op == 6) {
            int idOrd = leerEntero("ID de la orden a anular: ");
            OrdenServicio o;
            CodigoResultado res = OperacionesOrdenes::buscarPorID(idOrd, o);
            if (res != CodigoResultado::OK) {
                imprimirCodigoError(res);
            } else {
                mostrarFichaOrden(o);
                if (leerConfirmacion("Confirma anular esta orden?")) {
                    imprimirCodigoError(OperacionesOrdenes::anularOrden(idOrd));
                }
            }
            pausar();
        } else if (op == 7) {
            char est[12];
            leerCadena("Estado (ABIERTA, CERRADA, ANULADA): ", est, sizeof(est));
            OrdenServicio lista[MAX_RESULTADOS];
            int cant = 0;
            bool hayMas = false;
            CodigoResultado res = OperacionesOrdenes::listarPorEstado(est, lista, cant, hayMas);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) mostrarFichaOrden(lista[i]);
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 8 || op == 9) {
            int idFiltro = leerEntero(op == 8 ? "ID del vehiculo: " : "ID del mecanico: ");
            OrdenServicio lista[MAX_RESULTADOS];
            int cant = 0;
            bool hayMas = false;
            CodigoResultado res = (op == 8)
                ? OperacionesOrdenes::listarPorVehiculo(idFiltro, lista, cant, hayMas)
                : OperacionesOrdenes::listarPorMecanico(idFiltro, lista, cant, hayMas);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) mostrarFichaOrden(lista[i]);
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        }
    }
}

void Interfaz::menuReportes() {
    int op = -1;
    while (op != 0) {
        std::cout << "\n--- REPORTES Y ESTADISTICAS ---\n"
                  << "1. Ingresos por rango de fechas\n"
                  << "2. Top repuestos mas utilizados\n"
                  << "3. Carga de trabajo y facturacion por mecanico\n"
                  << "4. Vehiculos con mayor inversion\n"
                  << "0. Volver\n";
        op = leerEntero("Opcion: ");

        if (op == 1) {
            char fIni[11], fFin[11];
            leerCadena("Fecha inicio (YYYY-MM-DD): ", fIni, sizeof(fIni));
            leerCadena("Fecha fin (YYYY-MM-DD): ", fFin, sizeof(fFin));
            int cerradas = 0;
            float mo = 0.0f, rep = 0.0f, total = 0.0f;
            CodigoResultado res = Reportes::ingresosPorRangoFechas(fIni, fFin, cerradas, mo, rep, total);
            if (res == CodigoResultado::OK) {
                std::cout << std::fixed << std::setprecision(2)
                          << "\n  Ordenes cerradas : " << cerradas
                          << "\n  Total Mano Obra  : $" << mo
                          << "\n  Total Repuestos  : $" << rep
                          << "\n  INGRESO TOTAL    : $" << total << "\n";
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 2) {
            EstadisticaRepuesto top[MAX_TOP_REPUESTOS];
            int cant = 0;
            CodigoResultado res = Reportes::topRepuestosMasUsados(top, cant);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) {
                    std::cout << "  #" << (i + 1) << " [" << top[i].codigo << "] " << top[i].nombre
                              << " | Usados: " << top[i].cantidadTotalUsada
                              << " | Facturado: $" << std::fixed << std::setprecision(2)
                              << top[i].ingresoTotalGenerado << "\n";
                }
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 3) {
            EstadisticaMecanico lista[MAX_RESULTADOS];
            int cant = 0;
            bool hayMas = false;
            CodigoResultado res = Reportes::cargaPorMecanico(lista, cant, hayMas);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) {
                    std::cout << "  [ID " << lista[i].idMecanico << "] " << lista[i].nombre
                              << " (" << lista[i].especialidad << ")"
                              << " | Abiertas: " << lista[i].ordenesAbiertas
                              << " | Cerradas: " << lista[i].ordenesCerradas
                              << " | Facturado: $" << std::fixed << std::setprecision(2)
                              << lista[i].totalFacturado << "\n";
                }
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        } else if (op == 4) {
            EstadisticaVehiculo top[MAX_TOP_REPUESTOS];
            int cant = 0;
            CodigoResultado res = Reportes::vehiculosMayorInversion(top, cant);
            if (res == CodigoResultado::OK) {
                for (int i = 0; i < cant; ++i) {
                    std::cout << "  #" << (i + 1) << " [" << top[i].placa << "] " << top[i].marcaModelo
                              << " | Ordenes cerradas: " << top[i].cantidadOrdenes
                              << " | Inversion total: $" << std::fixed << std::setprecision(2)
                              << top[i].inversionTotal << "\n";
                }
            } else {
                imprimirCodigoError(res);
            }
            pausar();
        }
    }
}

void Interfaz::menuMantenimiento() {
    int op = -1;
    while (op != 0) {
        std::cout << "\n--- MANTENIMIENTO Y RESPALDOS ---\n"
                  << "1. Verificar integridad de archivos binarios\n"
                  << "2. Crear respaldo de seguridad (backup)\n"
                  << "0. Volver\n";
        op = leerEntero("Opcion: ");

        if (op == 1) {
            char reporte[1024];
            Reportes::verificarIntegridadArchivos(reporte, sizeof(reporte));
            std::cout << "\n" << reporte;
            pausar();
        } else if (op == 2) {
            char carpeta[120];
            leerCadena("Nombre de carpeta destino (ej. backup_datos): ", carpeta, sizeof(carpeta));
            if (Reportes::crearRespaldoDatos(carpeta)) {
                std::cout << "  [OK] Respaldo creado exitosamente en '" << carpeta << "/'.\n";
            } else {
                std::cout << "  [ERROR] No se pudieron copiar todos los archivos.\n";
            }
            pausar();
        }
    }
}

void Interfaz::ejecutarAplicacion() {
    if (!OperacionesTaller::inicializarArchivosSistema()) {
        std::cout << "[CRITICO] No se pudieron inicializar los archivos del sistema en 'datos/'.\n";
        return;
    }

    if (!OperacionesTaller::existeArchivoTaller()) {
        configurarTallerInicial();
    }

    int op = -1;
    while (op != 0) {
        Taller t;
        OperacionesTaller::leerTaller(t);
        std::cout << "\n============================================\n"
                  << "  SISTEMA DE GESTION DE TALLER MECANICO v3\n"
                  << "  " << (t.estaCompleto() ? t.getNombre() : "TALLER SIN CONFIGURAR") << "\n"
                  << "============================================\n"
                  << "1. Datos del Taller\n"
                  << "2. Vehiculos\n"
                  << "3. Mecanicos\n"
                  << "4. Repuestos e Inventario\n"
                  << "5. Ordenes de Servicio\n"
                  << "6. Reportes y Estadisticas\n"
                  << "7. Mantenimiento y Respaldos\n"
                  << "0. Salir\n";
        op = leerEntero("Seleccione una opcion: ");

        switch (op) {
            case 1: menuTaller(); break;
            case 2: menuVehiculos(); break;
            case 3: menuMecanicos(); break;
            case 4: menuRepuestos(); break;
            case 5: menuOrdenes(); break;
            case 6: menuReportes(); break;
            case 7: menuMantenimiento(); break;
            case 0: std::cout << "Saliendo del sistema...\n"; break;
            default: std::cout << "  [!] Opcion invalida.\n"; break;
        }
    }
}

} // namespace tm_v3