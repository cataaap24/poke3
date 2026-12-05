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
// Solo escucha en 127.0.0.1: el juego es local y nadie de la red puede
// conectarse a tu computador a traves de el.
// ---------------------------------------------------------------------------
#include "Batalla.h"
#include "RegistroPartidas.h"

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
    Servidor(std::filesystem::path rutaWeb, std::filesystem::path rutaRegistro);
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
    };

    void configurarRutas();
    Partida& buscarPartida(const std::string& id); // lanza ErrorNoEncontrado
    void limpiarPartidasViejas();
    void registrarSiTermino(Partida& p);

    // Envuelve cada ruta: convierte las excepciones en respuestas HTTP.
    template <typename Funcion>
    void responder(httplib::Response& res, Funcion&& f);

    std::filesystem::path rutaWeb_;
    RegistroPartidas registro_;
    std::unique_ptr<httplib::Server> http_;
    std::map<std::string, Partida> partidas_;
    std::mutex mutex_;
    unsigned long contador_ = 0;
};

} // namespace poke
