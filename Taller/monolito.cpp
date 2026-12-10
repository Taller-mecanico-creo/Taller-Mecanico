#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <vector>
#include <string>

constexpr int CAPACIDAD = 6;
std::string codigos[CAPACIDAD] = {"P1", "P2", "P3", "P4", "P5", "P6"};
std::string zonas[CAPACIDAD] = {"Norte", "Norte", "Sur", "Sur", "Este", "Este"};
int prestamos[CAPACIDAD] = {0, 0, 0, 0, 0, 0};
bool prestadas[CAPACIDAD] = {};

// Datos del catálogo administrados por índice en el sistema original.
std::string nombres[CAPACIDAD] = {
    "Proyector", "Portatil", "Camara", "Microfono", "Tableta", "Grabadora"
};
std::string categorias[CAPACIDAD] = {
    "Video", "Computo", "Video", "Audio", "Computo", "Audio"
};
bool enMantenimiento[CAPACIDAD] = {};
int mantenimientos[CAPACIDAD] = {};
int devoluciones[CAPACIDAD] = {};

// El historial usa columnas paralelas y conserva los eventos durante la sesión.
std::vector<std::string> historialAccion;
std::vector<std::string> historialCodigo;
std::vector<std::string> historialZona;

const std::array<std::string, 3> ZONAS = {"Norte", "Sur", "Este"};
const std::array<std::string, 3> CATEGORIAS = {"Audio", "Computo", "Video"};

void registrarEvento(const std::string& accion, int i) {
    historialAccion.push_back(accion);
    historialCodigo.push_back(codigos[i]);
    historialZona.push_back(zonas[i]);
}

int buscar(const std::string& codigo) {
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (codigos[i] == codigo) {
            return i;
        }
    }
    return -1;
}

bool prestar(const std::string& codigo) {
    const int i = buscar(codigo);
    if (i == -1 || prestadas[i] || enMantenimiento[i]) {
        return false;
    }
    prestadas[i] = true;
    ++prestamos[i];
    registrarEvento("PRESTAMO", i);
    return true;
}

bool devolver(const std::string& codigo) {
    const int i = buscar(codigo);
    if (i == -1 || !prestadas[i]) {
        return false;
    }
    prestadas[i] = false;
    ++devoluciones[i];
    registrarEvento("DEVOLUCION", i);
    return true;
}

int contarDisponibles(const std::string& zona) {
    int total = 0;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (zonas[i] == zona && !prestadas[i] && !enMantenimiento[i]) {
            ++total;
        }
    }
    return total;
}

int consultarPrestamos(const std::string& codigo) {
    const int i = buscar(codigo);
    return i == -1 ? -1 : prestamos[i];
}


bool zonaValida(const std::string& zona) {
    return std::find(ZONAS.begin(), ZONAS.end(), zona) != ZONAS.end();
}

bool categoriaValida(const std::string& categoria) {
    return std::find(CATEGORIAS.begin(), CATEGORIAS.end(), categoria)
        != CATEGORIAS.end();
}

std::string estadoEquipo(int i) {
    if (enMantenimiento[i]) {
        return "MANTENIMIENTO";
    }
    if (prestadas[i]) {
        return "PRESTADO";
    }
    return "DISPONIBLE";
}

bool iniciarMantenimiento(const std::string& codigo) {
    const int i = buscar(codigo);
    if (i == -1 || prestadas[i] || enMantenimiento[i]) {
        return false;
    }

    enMantenimiento[i] = true;
    ++mantenimientos[i];
    registrarEvento("MANTENIMIENTO", i);
    return true;
}

bool finalizarMantenimiento(const std::string& codigo) {
    const int i = buscar(codigo);
    if (i == -1 || !enMantenimiento[i]) {
        return false;
    }

    enMantenimiento[i] = false;
    registrarEvento("HABILITACION", i);
    return true;
}

bool trasladar(const std::string& codigo, const std::string& destino) {
    const int i = buscar(codigo);
    if (i == -1 || !zonaValida(destino)) {
        return false;
    }
    if (prestadas[i] || enMantenimiento[i] || zonas[i] == destino) {
        return false;
    }

    zonas[i] = destino;
    registrarEvento("TRASLADO", i);
    return true;
}

int contarEnZona(const std::string& zona) {
    int cantidad = 0;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (zonas[i] == zona) {
            ++cantidad;
        }
    }
    return cantidad;
}

int contarPrestadosEnZona(const std::string& zona) {
    int cantidad = 0;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (zonas[i] == zona && prestadas[i]) {
            ++cantidad;
        }
    }
    return cantidad;
}

int contarMantenimientoEnZona(const std::string& zona) {
    int cantidad = 0;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (zonas[i] == zona && enMantenimiento[i]) {
            ++cantidad;
        }
    }
    return cantidad;
}

int sumarPrestamosEnZona(const std::string& zona) {
    int total = 0;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (zonas[i] == zona) {
            total += prestamos[i];
        }
    }
    return total;
}

int sumarPrestamosCategoria(const std::string& categoria) {
    int total = 0;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (categorias[i] == categoria) {
            total += prestamos[i];
        }
    }
    return total;
}

int contarDisponiblesCategoria(const std::string& categoria) {
    int total = 0;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (categorias[i] == categoria && !prestadas[i] && !enMantenimiento[i]) {
            ++total;
        }
    }
    return total;
}

std::vector<int> ordenarPorPrestamos(std::vector<int> indices) {
    std::sort(indices.begin(), indices.end(), [](int primero, int segundo) {
        if (prestamos[primero] != prestamos[segundo]) {
            return prestamos[primero] > prestamos[segundo];
        }
        return codigos[primero] < codigos[segundo];
    });
    return indices;
}

std::vector<int> equiposDeZona(const std::string& zona) {
    std::vector<int> indices;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (zonas[i] == zona) {
            indices.push_back(i);
        }
    }
    return indices;
}

std::vector<int> equiposDeCategoria(const std::string& categoria) {
    std::vector<int> indices;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (categorias[i] == categoria) {
            indices.push_back(i);
        }
    }
    return indices;
}

std::vector<int> equiposDisponibles() {
    std::vector<int> indices;
    for (int i = 0; i < CAPACIDAD; ++i) {
        if (!prestadas[i] && !enMantenimiento[i]) {
            indices.push_back(i);
        }
    }
    return indices;
}

void imprimirFilaEquipo(int i) {
    std::cout << codigos[i] << " | "
              << nombres[i] << " | "
              << zonas[i] << " | "
              << categorias[i] << " | "
              << estadoEquipo(i) << '\n';
}

void imprimirFicha(const std::string& codigo) {
    const int i = buscar(codigo);
    if (i == -1) {
        std::cout << "EQUIPO INEXISTENTE\n";
        return;
    }

    imprimirFilaEquipo(i);
    std::cout << "PRESTAMOS " << prestamos[i] << '\n';
    std::cout << "DEVOLUCIONES " << devoluciones[i] << '\n';
    std::cout << "MANTENIMIENTOS " << mantenimientos[i] << '\n';
}

void imprimirLista(const std::vector<int>& indices) {
    if (indices.empty()) {
        std::cout << "SIN EQUIPOS\n";
        return;
    }

    for (int i : indices) {
        imprimirFilaEquipo(i);
    }
}

void imprimirZona(const std::string& zona) {
    if (!zonaValida(zona)) {
        std::cout << "ZONA INEXISTENTE\n";
        return;
    }
    imprimirLista(equiposDeZona(zona));
}

void imprimirCategoria(const std::string& categoria) {
    if (!categoriaValida(categoria)) {
        std::cout << "CATEGORIA INEXISTENTE\n";
        return;
    }
    imprimirLista(equiposDeCategoria(categoria));
}

void imprimirResumenZona(const std::string& zona) {
    if (!zonaValida(zona)) {
        std::cout << "ZONA INEXISTENTE\n";
        return;
    }

    const int total = contarEnZona(zona);
    const int disponibles = contarDisponibles(zona);
    const int prestados = contarPrestadosEnZona(zona);
    const int mantenimiento = contarMantenimientoEnZona(zona);
    const double ocupacion = total == 0 ? 0.0 : 100.0 * prestados / total;

    std::cout << "ZONA " << zona << '\n';
    std::cout << "TOTAL " << total << '\n';
    std::cout << "DISPONIBLES " << disponibles << '\n';
    std::cout << "PRESTADOS " << prestados << '\n';
    std::cout << "MANTENIMIENTO " << mantenimiento << '\n';
    std::cout << "PRESTAMOS DE EQUIPOS EN ZONA " << sumarPrestamosEnZona(zona) << '\n';
    std::cout << "OCUPACION " << std::fixed << std::setprecision(1)
              << ocupacion << "%\n";
}

void imprimirResumenCategorias() {
    for (const std::string& categoria : CATEGORIAS) {
        const auto indices = equiposDeCategoria(categoria);
        const int disponibles = contarDisponiblesCategoria(categoria);
        const int prestamosAcumulados = sumarPrestamosCategoria(categoria);

        std::cout << categoria
                  << " | TOTAL " << indices.size()
                  << " | DISPONIBLES " << disponibles
                  << " | PRESTAMOS " << prestamosAcumulados << '\n';
    }
}

void imprimirRanking(const std::string& zona) {
    if (!zonaValida(zona)) {
        std::cout << "ZONA INEXISTENTE\n";
        return;
    }

    const auto indices = ordenarPorPrestamos(equiposDeZona(zona));
    if (indices.empty()) {
        std::cout << "SIN EQUIPOS\n";
        return;
    }

    int posicion = 1;
    for (int i : indices) {
        std::cout << posicion << " | "
                  << codigos[i] << " | "
                  << prestamos[i] << '\n';
        ++posicion;
    }
}

void imprimirEvento(std::size_t i) {
    std::cout << i + 1 << " | "
              << historialAccion[i] << " | "
              << historialCodigo[i] << " | "
              << historialZona[i] << '\n';
}

void imprimirHistorialEquipo(const std::string& codigo) {
    if (buscar(codigo) == -1) {
        std::cout << "EQUIPO INEXISTENTE\n";
        return;
    }

    bool encontro = false;
    for (std::size_t i = 0; i < historialCodigo.size(); ++i) {
        if (historialCodigo[i] == codigo) {
            imprimirEvento(i);
            encontro = true;
        }
    }
    if (!encontro) {
        std::cout << "SIN MOVIMIENTOS\n";
    }
}

void imprimirHistorialZona(const std::string& zona) {
    if (!zonaValida(zona)) {
        std::cout << "ZONA INEXISTENTE\n";
        return;
    }

    bool encontro = false;
    for (std::size_t i = 0; i < historialZona.size(); ++i) {
        if (historialZona[i] == zona) {
            imprimirEvento(i);
            encontro = true;
        }
    }
    if (!encontro) {
        std::cout << "SIN MOVIMIENTOS\n";
    }
}

void imprimirActividad() {
    int altasMantenimiento = 0;
    int devolucionesRegistradas = 0;
    int prestamosRegistrados = 0;
    int trasladosRegistrados = 0;
    int habilitaciones = 0;

    for (const std::string& accion : historialAccion) {
        if (accion == "PRESTAMO") {
            ++prestamosRegistrados;
        } else if (accion == "DEVOLUCION") {
            ++devolucionesRegistradas;
        } else if (accion == "MANTENIMIENTO") {
            ++altasMantenimiento;
        } else if (accion == "TRASLADO") {
            ++trasladosRegistrados;
        } else if (accion == "HABILITACION") {
            ++habilitaciones;
        }
    }

    std::cout << "PRESTAMOS " << prestamosRegistrados << '\n';
    std::cout << "DEVOLUCIONES " << devolucionesRegistradas << '\n';
    std::cout << "MANTENIMIENTOS " << altasMantenimiento << '\n';
    std::cout << "HABILITACIONES " << habilitaciones << '\n';
    std::cout << "TRASLADOS " << trasladosRegistrados << '\n';
}

void imprimirAyuda() {
    std::cout << "OPERACIONES\n"
              << "  prestar CODIGO\n"
              << "  devolver CODIGO\n"
              << "  mantenimiento CODIGO\n"
              << "  habilitar CODIGO\n"
              << "  trasladar CODIGO ZONA\n"
              << "CONSULTAS\n"
              << "  disponibles ZONA\n"
              << "  prestamos CODIGO\n"
              << "  ficha CODIGO\n"
              << "  zona ZONA\n"
              << "  categoria CATEGORIA\n"
              << "  lista-disponibles\n"
              << "REPORTES\n"
              << "  resumen ZONA\n"
              << "  categorias\n"
              << "  ranking ZONA\n"
              << "  historial CODIGO\n"
              << "  historial-zona ZONA\n"
              << "  actividad\n"
              << "  fin\n";
}

void imprimirResultado(bool operacionExitosa) {
    if (operacionExitosa) {
        std::cout << "OK\n";
    } else {
        std::cout << "RECHAZADO\n";
    }
}

bool procesarSinArgumentos(const std::string& comando) {
    if (comando == "ayuda") {
        imprimirAyuda();
        return true;
    }
    if (comando == "categorias") {
        imprimirResumenCategorias();
        return true;
    }
    if (comando == "actividad") {
        imprimirActividad();
        return true;
    }
    if (comando == "lista-disponibles") {
        imprimirLista(equiposDisponibles());
        return true;
    }
    return false;
}

void procesarOperacion(const std::string& comando, const std::string& argumento) {
    if (comando == "prestar") {
        imprimirResultado(prestar(argumento));
    } else if (comando == "devolver") {
        imprimirResultado(devolver(argumento));
    } else if (comando == "disponibles") {
        std::cout << contarDisponibles(argumento) << '\n';
    } else if (comando == "prestamos") {
        std::cout << consultarPrestamos(argumento) << '\n';
    } else if (comando == "mantenimiento") {
        imprimirResultado(iniciarMantenimiento(argumento));
    } else if (comando == "habilitar") {
        imprimirResultado(finalizarMantenimiento(argumento));
    } else if (comando == "ficha") {
        imprimirFicha(argumento);
    } else if (comando == "zona") {
        imprimirZona(argumento);
    } else if (comando == "categoria") {
        imprimirCategoria(argumento);
    } else if (comando == "resumen") {
        imprimirResumenZona(argumento);
    } else if (comando == "ranking") {
        imprimirRanking(argumento);
    } else if (comando == "historial") {
        imprimirHistorialEquipo(argumento);
    } else if (comando == "historial-zona") {
        imprimirHistorialZona(argumento);
    } else {
        std::cout << "COMANDO INVALIDO\n";
    }
}

int main() {
    std::string comando;
    while (std::cin >> comando) {
        if (comando == "fin") {
            break;
        }

        if (procesarSinArgumentos(comando)) {
            continue;
        }

        std::string argumento;
        if (!(std::cin >> argumento)) {
            break;
        }

        if (comando == "trasladar") {
            std::string destino;
            if (!(std::cin >> destino)) {
                break;
            }
            imprimirResultado(trasladar(argumento, destino));
        } else {
            procesarOperacion(comando, argumento);
        }
    }
}
