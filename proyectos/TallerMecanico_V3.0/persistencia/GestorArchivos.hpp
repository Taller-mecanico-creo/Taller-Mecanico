#ifndef GESTOR_ARCHIVOS_HPP
#define GESTOR_ARCHIVOS_HPP

#include <cstddef>
#include <ctime>
#include <fstream>
#include <type_traits>

#ifdef _WIN32
    #include <direct.h>
#else
    #include <sys/stat.h>
#endif

#include "../utilidades/TiposBase.hpp"

namespace tm_v3 {

class GestorArchivos {
private:
    static long calcularOffset(int id, std::size_t tamanioEstructura) {
        int indiceFisico = id - 1;
        return static_cast<long>(sizeof(ArchivoHeader) +
                                 static_cast<std::size_t>(indiceFisico) * tamanioEstructura);
    }

public:
    GestorArchivos() = delete;
    GestorArchivos(const GestorArchivos&) = delete;
    GestorArchivos& operator=(const GestorArchivos&) = delete;

    static void crearDirectorio(const char* ruta) {
        #ifdef _WIN32
            _mkdir(ruta);
        #else
            mkdir(ruta, 0755);
        #endif
    }

    // Operaciones de Header 

    static bool inicializarArchivo(const char* ruta) {
        std::ifstream prueba(ruta, std::ios::binary);
        if (prueba.is_open()) {
            prueba.seekg(0, std::ios::end);
            std::streampos tam = prueba.tellg();
            prueba.close();
            if (tam >= static_cast<std::streampos>(sizeof(ArchivoHeader))) {
                return true;
            }
        }

        std::ofstream crear(ruta, std::ios::binary | std::ios::out);
        if (!crear.is_open()) return false;

        ArchivoHeader headerInicial = {0, 1, 0, 1};
        crear.write(reinterpret_cast<const char*>(&headerInicial), sizeof(ArchivoHeader));
        bool exito = crear.good();
        crear.close();
        return exito;
    }

    static bool leerHeader(const char* ruta, ArchivoHeader& header) {
        std::ifstream archivo(ruta, std::ios::binary);
        if (!archivo.is_open()) return false;

        archivo.seekg(0, std::ios::beg);
        archivo.read(reinterpret_cast<char*>(&header), sizeof(ArchivoHeader));
        bool exito = archivo.good();
        archivo.close();
        return exito;
    }

    static bool actualizarHeader(const char* ruta, const ArchivoHeader& header) {
        std::fstream archivo(ruta, std::ios::binary | std::ios::in | std::ios::out);
        if (!archivo.is_open()) return false;

        archivo.seekp(0, std::ios::beg);
        archivo.write(reinterpret_cast<const char*>(&header), sizeof(ArchivoHeader));
        bool exito = archivo.good();
        archivo.close();
        return exito;
    }

    static int obtenerTotalRegistros(const char* ruta) {
        ArchivoHeader h;
        if (!leerHeader(ruta, h)) return 0;
        return h.cantidadRegistros;
    }

    // Las 5 Operaciones Genéricas de Registro

    template <typename T>
    static CodigoResultado guardar(const char* ruta, T& nuevo, int& idAsignado) {
        static_assert(std::is_trivially_copyable<T>::value,
                      "T debe ser trivialmente copiable para guardarse en binario");

        ArchivoHeader h;
        if (!leerHeader(ruta, h)) return CodigoResultado::ERROR_ARCHIVO;

        std::time_t ahora = std::time(nullptr);
        nuevo.setId(h.proximoID);
        nuevo.setEliminado(false);
        nuevo.setFechaCreacion(ahora);
        nuevo.setFechaUltimaModificacion(ahora);

        std::fstream archivo(ruta, std::ios::binary | std::ios::in | std::ios::out);
        if (!archivo.is_open()) return CodigoResultado::ERROR_ARCHIVO;

        long pos = calcularOffset(nuevo.getId(), sizeof(T));
        archivo.seekp(pos, std::ios::beg);
        archivo.write(reinterpret_cast<const char*>(&nuevo), sizeof(T));
        if (!archivo.good()) {
            archivo.close();
            return CodigoResultado::ERROR_ARCHIVO;
        }
        archivo.close();

        h.cantidadRegistros++;
        h.registrosActivos++;
        h.proximoID++;
        if (!actualizarHeader(ruta, h)) return CodigoResultado::ERROR_ARCHIVO;

        idAsignado = nuevo.getId();
        return CodigoResultado::OK;
    }

    template <typename T>
    static CodigoResultado leerPorID(const char* ruta, int id, T& registro, long* posBytesLeida = nullptr) {
        static_assert(std::is_trivially_copyable<T>::value,
                      "T debe ser trivialmente copiable para leerse en binario");

        ArchivoHeader h;
        if (!leerHeader(ruta, h)) return CodigoResultado::ERROR_ARCHIVO;
        if (id < 1 || id > h.cantidadRegistros) return CodigoResultado::NO_EXISTE;

        std::ifstream archivo(ruta, std::ios::binary);
        if (!archivo.is_open()) return CodigoResultado::ERROR_ARCHIVO;

        long pos = calcularOffset(id, sizeof(T));
        if (posBytesLeida != nullptr) *posBytesLeida = pos;

        archivo.seekg(pos, std::ios::beg);
        archivo.read(reinterpret_cast<char*>(&registro), sizeof(T));
        bool ok = archivo.good();
        archivo.close();

        return ok ? CodigoResultado::OK : CodigoResultado::ERROR_ARCHIVO;
    }

    template <typename T>
    static CodigoResultado sobrescribir(const char* ruta, T& registro) {
        static_assert(std::is_trivially_copyable<T>::value,
                      "T debe ser trivialmente copiable para sobrescribirse en binario");

        ArchivoHeader h;
        if (!leerHeader(ruta, h)) return CodigoResultado::ERROR_ARCHIVO;
        if (registro.getId() < 1 || registro.getId() > h.cantidadRegistros) {
            return CodigoResultado::NO_EXISTE;
        }

        registro.setFechaUltimaModificacion(std::time(nullptr));

        std::fstream archivo(ruta, std::ios::binary | std::ios::in | std::ios::out);
        if (!archivo.is_open()) return CodigoResultado::ERROR_ARCHIVO;

        long pos = calcularOffset(registro.getId(), sizeof(T));
        archivo.seekp(pos, std::ios::beg);
        archivo.write(reinterpret_cast<const char*>(&registro), sizeof(T));
        bool ok = archivo.good();
        archivo.close();

        return ok ? CodigoResultado::OK : CodigoResultado::ERROR_ARCHIVO;
    }

    template <typename T>
    static CodigoResultado eliminar(const char* ruta, int id) {
        static_assert(std::is_trivially_copyable<T>::value,
                      "T debe ser trivialmente copiable para borrado logico");

        T registro;
        CodigoResultado res = leerPorID<T>(ruta, id, registro);
        if (res != CodigoResultado::OK) return res;
        if (registro.isEliminado()) return CodigoResultado::ELIMINADO;

        registro.setEliminado(true);
        res = sobrescribir<T>(ruta, registro);
        if (res != CodigoResultado::OK) return res;

        ArchivoHeader h;
        if (!leerHeader(ruta, h)) return CodigoResultado::ERROR_ARCHIVO;
        if (h.registrosActivos > 0) h.registrosActivos--;
        if (!actualizarHeader(ruta, h)) return CodigoResultado::ERROR_ARCHIVO;

        return CodigoResultado::OK;
    }

    static CodigoResultado contarActivos(const char* ruta, int& cantidad) {
        ArchivoHeader h;
        if (!leerHeader(ruta, h)) return CodigoResultado::ERROR_ARCHIVO;
        cantidad = h.registrosActivos;
        return CodigoResultado::OK;
    }

    // Recorrido Genérico (1 registro en RAM a la vez)
    template <typename T, typename Funcion>
    static CodigoResultado recorrer(const char* ruta, Funcion accion) {
        static_assert(std::is_trivially_copyable<T>::value,
                      "T debe ser trivialmente copiable para recorrido binario");

        std::ifstream archivo(ruta, std::ios::binary);
        if (!archivo.is_open()) return CodigoResultado::ERROR_ARCHIVO;

        archivo.seekg(sizeof(ArchivoHeader), std::ios::beg);
        T registro;
        while (archivo.read(reinterpret_cast<char*>(&registro), sizeof(T))) {
            if (!accion(registro)) {
                break;
            }
        }
        archivo.close();
        return CodigoResultado::OK;
    }
};

} // namespace tm_v3

#endif