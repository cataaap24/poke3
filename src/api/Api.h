#pragma once
// ---------------------------------------------------------------------------
// API del juego, independiente de como llegan las peticiones.
//
// Recibe (metodo, ruta, cuerpo) como texto y devuelve (estado, JSON). No sabe
// si la peticion vino por HTTP (servidor nativo con httplib) o desde
// JavaScript dentro del navegador (version WebAssembly en GitHub Pages).
// Los dos "adaptadores" son delgados y toda la logica vive aqui una sola vez.
//
//   GET  /api/salud
//   POST /api/batallas                  crear batalla rapida
//   GET  /api/batallas/{id}             estado
//   POST /api/batallas/{id}/accion      accion de un jugador (o rendirse)
//   POST /api/batallas/{id}/reemplazo   Pokemon que entra tras debilitarse
//   GET  /api/historial                 partidas terminadas y victorias
//   GET  /api/aventura?jugador=X        progreso guardado (o null)
//   POST /api/aventura                  empezar aventura
//   POST /api/aventura/combate          combatir contra el lider actual
//   POST /api/aventura/evolucionar | movimientos | recompensa | primero | abandonar
// ---------------------------------------------------------------------------
#include "Almacen.h"
#include "RegistroAventuras.h"
#include "RegistroPartidas.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace poke {

struct Respuesta {
    int estado = 200;
    nlohmann::json cuerpo;
};

class Api {
public:
    explicit Api(Almacen& almacen);

    // Punto de entrada unico. 'ruta' puede traer consulta: /api/aventura?jugador=Cata
    // Nunca lanza: cualquier error se convierte en una Respuesta con su codigo.
    Respuesta atender(const std::string& metodo, const std::string& ruta, const std::string& cuerpo);

private:
    using Json = nlohmann::json;
    using Parametros = std::map<std::string, std::string>;

    struct Partida {
        std::unique_ptr<Batalla> batalla;
        bool registrada = false;
        std::chrono::steady_clock::time_point ultimoUso;
        std::string aventura;  // jugador de la aventura, si es un combate de aventura
        Json estadoFinal;      // estado al terminar (despues el equipo vuelve a la aventura)
    };

    Respuesta enrutar(const std::string& metodo, const std::vector<std::string>& partes,
                      const Parametros& params, const std::string& cuerpo);

    // Batallas rapidas
    Respuesta crearBatalla(const Json& cuerpo);
    Respuesta estadoBatalla(const std::string& id);
    Respuesta accion(const std::string& id, const Json& cuerpo);
    Respuesta reemplazo(const std::string& id, const Json& cuerpo);
    Respuesta historial();

    // Aventura
    Respuesta obtenerAventura(const std::string& jugador);
    Respuesta crearAventura(const Json& cuerpo);
    Respuesta combateAventura(const Json& cuerpo);
    Respuesta cambioAventura(const std::string& que, const Json& cuerpo);
    Respuesta abandonarAventura(const Json& cuerpo);

    // Utilidades
    std::string guardarPartida(std::unique_ptr<Batalla> b, const std::string& prefijo, const std::string& aventura);
    Partida& buscarPartida(const std::string& id);
    Json estadoDe(Partida& p, const std::string& id);
    void alTerminar(Partida& p, Json& respuesta);
    void limpiarPartidasViejas();
    void descartarCombatesDe(const std::string& jugador);
    static std::string jugadorDe(const Json& cuerpo, const Parametros& params);

    RegistroPartidas registro_;
    RegistroAventuras aventuras_;
    std::map<std::string, Partida> partidas_;
    // El servidor nativo atiende varias peticiones a la vez (hilos): el
    // mutex evita que dos modifiquen la misma batalla al mismo tiempo.
    std::mutex mutex_;
    unsigned long contador_ = 0;
};

} // namespace poke
