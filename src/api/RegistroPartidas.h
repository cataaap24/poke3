#pragma once
// ---------------------------------------------------------------------------
// Registro de partidas terminadas, guardado como JSON en un Almacen.
// Reemplaza el "Ver historial" del menu original, pero ahora se conserva
// aunque se cierre el programa.
// ---------------------------------------------------------------------------
#include "Batalla.h"
#include "Almacen.h"

#include <nlohmann/json.hpp>

#include <mutex>
#include <string>

namespace poke {

class RegistroPartidas {
public:
    static constexpr size_t MAX_PARTIDAS = 100;

    RegistroPartidas(Almacen& almacen, std::string clave);

    // agrega el resumen y guarda el archivo; 'modo' reemplaza al de la batalla (p. ej. "aventura")
    void registrar(const Batalla& b, const std::string& modo = "");
    nlohmann::json listar() const;      // mas recientes primero
    nlohmann::json estadisticas() const; // victorias por jugador

private:
    void cargar();
    void guardar() const;

    Almacen& almacen_;   // referencia: el almacen vive mas que el registro
    std::string clave_;
    nlohmann::json partidas_ = nlohmann::json::array();
    // El servidor atiende varias peticiones a la vez (hilos). El mutex
    // evita que dos hilos modifiquen la lista al mismo tiempo.
    mutable std::mutex mutex_;
};

} // namespace poke
