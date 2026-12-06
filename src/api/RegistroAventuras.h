#pragma once
// ---------------------------------------------------------------------------
// Aventuras guardadas en un Almacen (una por nombre de jugador).
//
// Guarda "fotos" del progreso entre combates. Si cierras el juego en pleno
// combate, al volver la aventura sigue como estaba antes de ese combate.
// No tiene mutex propio: el Servidor lo usa siempre bajo su propio candado.
// ---------------------------------------------------------------------------
#include "Aventura.h"
#include "Almacen.h"

#include <nlohmann/json.hpp>

#include <map>
#include <memory>
#include <string>

namespace poke {

class RegistroAventuras {
public:
    RegistroAventuras(Almacen& almacen, std::string clave);

    bool existe(const std::string& jugador) const;
    // Devuelve la aventura en memoria (la carga del archivo si hace falta).
    Aventura& obtener(const std::string& jugador);   // lanza ErrorNoEncontrado
    Aventura& crear(std::unique_ptr<Aventura> nueva); // reemplaza la anterior de ese jugador
    // Guarda la aventura (debe estar fuera de combate).
    void guardar(const Aventura& a);
    // Descarta lo que pasó desde el último guardado (combate abandonado).
    Aventura& volverAlGuardado(const std::string& jugador);

private:
    static std::string clave(const std::string& jugador); // sin distinguir mayusculas
    void escribir() const;

    Almacen& almacen_;
    std::string claveAlmacen_;
    nlohmann::json guardadas_ = nlohmann::json::object();     // clave -> foto guardada
    std::map<std::string, std::unique_ptr<Aventura>> activas_; // clave -> objeto en memoria
};

} // namespace poke
