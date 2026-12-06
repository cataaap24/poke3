#pragma once
// ---------------------------------------------------------------------------
// Servidor HTTP local.
//
//   GET  /                          -> la interfaz web (carpeta web/)
//   GET  /api/salud                 -> comprobar que el servidor esta vivo
//   POST /api/batallas              -> crear una batalla
//   GET  /api/batallas/{id}         -> estado actual
//   POST /api/batallas/{id}/accion  -> enviar la accion de un jugador
//   POST /api/batallas/{id}/reemplazo -> escoger que Pokemon entra
//   GET  /api/historial             -> partidas terminadas y estadisticas
//
//   Modo aventura (el jugador va en el cuerpo o en ?jugador=):
//   GET  /api/aventura              -> progreso guardado
//   POST /api/aventura              -> empezar una aventura nueva
//   POST /api/aventura/combate      -> combatir contra el lider actual
//   POST /api/aventura/evolucionar  -> confirmar una evolucion
//   POST /api/aventura/movimientos  -> cambiar los movimientos de un Pokemon
//   POST /api/aventura/recompensa   -> sumar (o no) un Pokemon al equipo
//   POST /api/aventura/primero      -> escoger quien sale primero
//   POST /api/aventura/abandonar    -> cancelar un combate sin terminar
//
// Solo escucha en 127.0.0.1: el juego es local y nadie de la red puede
// conectarse a tu computador a traves de el.
// ---------------------------------------------------------------------------
#include "Batalla.h"
#include "RegistroPartidas.h"
#include "RegistroAventuras.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>

namespace httplib { class Server; struct Request; struct Response; }

namespace poke {

class Servidor {
public:
    Servidor(std::filesystem::path rutaWeb, std::filesystem::path rutaRegistro, std::filesystem::path rutaAventuras);
    ~Servidor(); // definido en el .cpp, donde httplib::Server ya esta completo

    // Intenta el puerto pedido y los siguientes si estan ocupados.
    // Devuelve el puerto que logro abrir, o -1.
    int abrir(int puertoInicial, int intentos = 10);
    void escuchar(); // bloquea hasta que se cierre el programa

private:
    struct Partida {
        std::unique_ptr<Batalla> batalla;
        bool registrada = false;
        std::chrono::steady_clock::time_point ultimoUso;
        std::string aventura;          // jugador de la aventura, si es un combate de aventura
        nlohmann::json estadoFinal;    // estado al terminar (despues el equipo vuelve a la aventura)
    };

    void configurarRutas();
    void rutasAventura();
    nlohmann::json estadoDe(Partida& p, const std::string& id);
    // Si la batalla termino: la anota en el historial y, si es de aventura,
    // devuelve el equipo a la aventura y agrega el resultado a la respuesta.
    void alTerminar(Partida& p, nlohmann::json& respuesta);
    void descartarCombatesDe(const std::string& jugador);
    Partida& buscarPartida(const std::string& id); // lanza ErrorNoEncontrado
    void limpiarPartidasViejas();

    // Envuelve cada ruta: convierte las excepciones en respuestas HTTP.
    template <typename Funcion>
    void responder(httplib::Response& res, Funcion&& f);

    std::filesystem::path rutaWeb_;
    RegistroPartidas registro_;
    RegistroAventuras aventuras_;
    std::unique_ptr<httplib::Server> http_;
    std::map<std::string, Partida> partidas_;
    std::mutex mutex_;
    unsigned long contador_ = 0;
};

} // namespace poke
