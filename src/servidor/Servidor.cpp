#include "Servidor.h"
#include "Serializacion.h"
#include "Excepciones.h"

#include <httplib.h>

#include <iostream>
#include <random>

namespace poke {

using json::Json;

namespace {
constexpr auto DURACION_MAXIMA = std::chrono::hours(3);
constexpr size_t MAX_PARTIDAS_ABIERTAS = 30;

void enviarJson(httplib::Response& res, const Json& cuerpo, int estado = 200) {
    res.status = estado;
    res.set_content(cuerpo.dump(), "application/json; charset=utf-8");
}
} // namespace

Servidor::Servidor(std::filesystem::path rutaWeb, std::filesystem::path rutaRegistro)
    : rutaWeb_(std::move(rutaWeb)), registro_(std::move(rutaRegistro)), http_(std::make_unique<httplib::Server>()) {
    configurarRutas();
}

Servidor::~Servidor() = default;

int Servidor::abrir(int puertoInicial, int intentos) {
    for (int p = puertoInicial; p < puertoInicial + intentos; ++p) {
        if (http_->bind_to_port("127.0.0.1", p)) return p;
    }
    return -1;
}

void Servidor::escuchar() { http_->listen_after_bind(); }

// ---------------------------------------------------------------------------
// Manejo de errores centralizado.
// Gracias a la jerarquia de excepciones, un solo catch (const ErrorJuego&)
// cubre todos los errores del juego, y cada uno trae su codigo HTTP.
// ---------------------------------------------------------------------------
template <typename Funcion>
void Servidor::responder(httplib::Response& res, Funcion&& f) {
    try {
        f();
    } catch (const ErrorJuego& e) {
        enviarJson(res, {{"error", e.what()}, {"categoria", e.categoria()}}, e.codigoHttp());
    } catch (const nlohmann::json::exception&) {
        enviarJson(res, {{"error", "El cuerpo de la petición no es un JSON válido"}, {"categoria", "json"}}, 400);
    } catch (const std::exception& e) {
        std::cerr << "Error interno: " << e.what() << "\n";
        enviarJson(res, {{"error", "Error interno del servidor"}, {"categoria", "interno"}}, 500);
    }
}

Servidor::Partida& Servidor::buscarPartida(const std::string& id) {
    auto it = partidas_.find(id);
    if (it == partidas_.end()) throw ErrorNoEncontrado("La batalla '" + id + "' no existe (¿se reinició el servidor?)");
    it->second.ultimoUso = std::chrono::steady_clock::now();
    return it->second;
}

void Servidor::limpiarPartidasViejas() {
    const auto ahora = std::chrono::steady_clock::now();
    for (auto it = partidas_.begin(); it != partidas_.end();) {
        if (ahora - it->second.ultimoUso > DURACION_MAXIMA) it = partidas_.erase(it);
        else ++it;
    }
    // Si aun hay demasiadas, se borra la que lleva mas tiempo sin usarse.
    while (partidas_.size() >= MAX_PARTIDAS_ABIERTAS) {
        auto masVieja = partidas_.begin();
        for (auto it = partidas_.begin(); it != partidas_.end(); ++it) {
            if (it->second.ultimoUso < masVieja->second.ultimoUso) masVieja = it;
        }
        partidas_.erase(masVieja);
    }
}

void Servidor::registrarSiTermino(Partida& p) {
    if (!p.registrada && p.batalla->fase() == Fase::Terminada) {
        registro_.registrar(*p.batalla);
        p.registrada = true;
    }
}

// ---------------------------------------------------------------------------
// Rutas
// ---------------------------------------------------------------------------
void Servidor::configurarRutas() {
    http_->set_payload_max_length(1024 * 1024); // 1 MB: un equipo de 6 ocupa unos pocos KB

    if (!http_->set_mount_point("/", rutaWeb_.string())) {
        std::cerr << "Aviso: no se encontro la carpeta web en " << rutaWeb_.string() << "\n";
    }
    // Sin cache: si editas el HTML o el JS, al recargar ves el cambio.
    http_->set_file_request_handler([](const httplib::Request&, httplib::Response& res) {
        res.set_header("Cache-Control", "no-store");
    });

    http_->Get("/api/salud", [](const httplib::Request&, httplib::Response& res) {
        enviarJson(res, {{"ok", true}, {"juego", "poke3"}, {"version", "2.0"}});
    });

    // Crear batalla
    http_->Post("/api/batallas", [this](const httplib::Request& req, httplib::Response& res) {
        responder(res, [&] {
            const Json cuerpo = Json::parse(req.body);
            const std::string modoTexto = json::campo<std::string>(cuerpo, "modo");
            if (modoTexto != "cpu" && modoTexto != "local") throw ErrorDatosInvalidos("Modo debe ser 'cpu' o 'local'");
            const Modo modo = modoTexto == "cpu" ? Modo::ContraCPU : Modo::DosJugadores;

            const Json jugadores = cuerpo.value("jugadores", Json::array());
            if (!jugadores.is_array() || jugadores.size() != 2) throw ErrorDatosInvalidos("Se necesitan 2 jugadores");

            auto j1 = std::make_unique<EntrenadorHumano>(json::campo<std::string>(jugadores[0], "nombre"),
                                                         json::equipoDesdeJson(jugadores[0].value("equipo", Json())),
                                                         Mochila::inicial());
            std::unique_ptr<Entrenador> j2;
            const std::string nombre2 = json::campo<std::string>(jugadores[1], "nombre");
            Equipo equipo2 = json::equipoDesdeJson(jugadores[1].value("equipo", Json()));
            if (modo == Modo::ContraCPU) {
                const Dificultad d = dificultadDesdeClave(cuerpo.value("dificultad", std::string("normal")));
                j2 = std::make_unique<EntrenadorCPU>(nombre2, std::move(equipo2), Mochila::inicial(),
                                                     EstrategiaIA::crear(d));
            } else {
                j2 = std::make_unique<EntrenadorHumano>(nombre2, std::move(equipo2), Mochila::inicial());
            }

            auto batalla = std::make_unique<Batalla>(std::move(j1), std::move(j2), modo);
            const Json eventos = json::aJson(batalla->historial());

            std::lock_guard<std::mutex> candado(mutex_);
            limpiarPartidasViejas();
            // Id corto y dificil de adivinar: contador + numero aleatorio.
            const std::string id = "b" + std::to_string(++contador_) + "x" +
                                   std::to_string(std::random_device{}() % 100000);
            Partida& p = partidas_[id];
            p.batalla = std::move(batalla);
            p.ultimoUso = std::chrono::steady_clock::now();
            enviarJson(res, {{"estado", json::estadoBatalla(*p.batalla, id)}, {"eventos", eventos}}, 201);
        });
    });

    // Estado de una batalla
    http_->Get(R"(/api/batallas/([A-Za-z0-9]+))", [this](const httplib::Request& req, httplib::Response& res) {
        responder(res, [&] {
            std::lock_guard<std::mutex> candado(mutex_);
            const std::string id = req.matches[1];
            Partida& p = buscarPartida(id);
            enviarJson(res, {{"estado", json::estadoBatalla(*p.batalla, id)}});
        });
    });

    // Accion de un jugador
    http_->Post(R"(/api/batallas/([A-Za-z0-9]+)/accion)", [this](const httplib::Request& req, httplib::Response& res) {
        responder(res, [&] {
            const Json cuerpo = Json::parse(req.body);
            const int lado = json::campo<int>(cuerpo, "lado");
            std::lock_guard<std::mutex> candado(mutex_);
            const std::string id = req.matches[1];
            Partida& p = buscarPartida(id);
            std::vector<Evento> eventos;
            if (json::campo<std::string>(cuerpo, "tipo") == "rendirse") {
                eventos = p.batalla->rendirse(lado);
            } else {
                eventos = p.batalla->registrarAccion(lado, json::accionDesdeJson(cuerpo));
            }
            registrarSiTermino(p);
            enviarJson(res, {{"estado", json::estadoBatalla(*p.batalla, id)}, {"eventos", json::aJson(eventos)}});
        });
    });

    // Reemplazo despues de un debilitado
    http_->Post(R"(/api/batallas/([A-Za-z0-9]+)/reemplazo)", [this](const httplib::Request& req, httplib::Response& res) {
        responder(res, [&] {
            const Json cuerpo = Json::parse(req.body);
            const int lado = json::campo<int>(cuerpo, "lado");
            const int pokemon = json::campo<int>(cuerpo, "pokemon");
            std::lock_guard<std::mutex> candado(mutex_);
            const std::string id = req.matches[1];
            Partida& p = buscarPartida(id);
            const auto eventos = p.batalla->registrarReemplazo(lado, pokemon);
            enviarJson(res, {{"estado", json::estadoBatalla(*p.batalla, id)}, {"eventos", json::aJson(eventos)}});
        });
    });

    http_->Get("/api/historial", [this](const httplib::Request&, httplib::Response& res) {
        responder(res, [&] {
            enviarJson(res, {{"partidas", registro_.listar()}, {"jugadores", registro_.estadisticas()}});
        });
    });

    // Cualquier otra ruta /api/... que no exista
    http_->set_error_handler([](const httplib::Request& req, httplib::Response& res) {
        if (req.path.rfind("/api/", 0) == 0 && res.status == 404 && res.body.empty()) {
            enviarJson(res, {{"error", "Ruta no encontrada: " + req.path}, {"categoria", "no_encontrado"}}, 404);
        }
    });
}

} // namespace poke
