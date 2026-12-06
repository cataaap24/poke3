#include "Api.h"
#include "Serializacion.h"
#include "Excepciones.h"

#include <cctype>
#include <iostream>
#include <random>

namespace poke {

using json::Json;

namespace {

constexpr auto DURACION_MAXIMA = std::chrono::hours(3);
constexpr size_t MAX_PARTIDAS_ABIERTAS = 30;

Respuesta ok(Json cuerpo, int estado = 200) { return {estado, std::move(cuerpo)}; }

Respuesta error(int estado, const std::string& mensaje, const std::string& categoria) {
    return {estado, Json{{"error", mensaje}, {"categoria", categoria}}};
}

// "Cata%20P" -> "Cata P", "a+b" -> "a b"
std::string decodificar(const std::string& texto) {
    std::string r;
    for (size_t i = 0; i < texto.size(); ++i) {
        if (texto[i] == '+') {
            r += ' ';
        } else if (texto[i] == '%' && i + 2 < texto.size() && std::isxdigit(static_cast<unsigned char>(texto[i + 1])) &&
                   std::isxdigit(static_cast<unsigned char>(texto[i + 2]))) {
            r += static_cast<char>(std::stoi(texto.substr(i + 1, 2), nullptr, 16));
            i += 2;
        } else {
            r += texto[i];
        }
    }
    return r;
}

std::vector<std::string> partir(const std::string& texto, char separador) {
    std::vector<std::string> partes;
    std::string actual;
    for (char c : texto) {
        if (c == separador) {
            if (!actual.empty()) partes.push_back(actual);
            actual.clear();
        } else {
            actual += c;
        }
    }
    if (!actual.empty()) partes.push_back(actual);
    return partes;
}

bool idValido(const std::string& id) {
    if (id.empty() || id.size() > 32) return false;
    for (char c : id) if (!std::isalnum(static_cast<unsigned char>(c))) return false;
    return true;
}

} // namespace

Api::Api(Almacen& almacen) : registro_(almacen, "partidas"), aventuras_(almacen, "aventuras") {}

// ---------------------------------------------------------------------------
// Entrada y manejo de errores
// ---------------------------------------------------------------------------
Respuesta Api::atender(const std::string& metodo, const std::string& ruta, const std::string& cuerpo) {
    // Separar la consulta (?jugador=Cata) de la ruta
    const size_t q = ruta.find('?');
    const std::string camino = ruta.substr(0, q);
    Parametros params;
    if (q != std::string::npos) {
        for (const auto& par : partir(ruta.substr(q + 1), '&')) {
            const size_t igual = par.find('=');
            params[decodificar(par.substr(0, igual))] = igual == std::string::npos ? "" : decodificar(par.substr(igual + 1));
        }
    }
    std::vector<std::string> partes = partir(camino, '/');
    if (partes.empty() || partes[0] != "api") return error(404, "Ruta no encontrada: " + camino, "no_encontrado");
    partes.erase(partes.begin());

    // Gracias a la jerarquia de excepciones, un solo catch (const ErrorJuego&)
    // cubre todos los errores del juego, y cada uno trae su codigo HTTP.
    try {
        return enrutar(metodo, partes, params, cuerpo);
    } catch (const ErrorJuego& e) {
        return error(e.codigoHttp(), e.what(), e.categoria());
    } catch (const nlohmann::json::exception&) {
        return error(400, "El cuerpo de la petición no es un JSON válido", "json");
    } catch (const std::exception& e) {
        std::cerr << "Error interno: " << e.what() << "\n";
        return error(500, "Error interno del servidor", "interno");
    }
}

Respuesta Api::enrutar(const std::string& metodo, const std::vector<std::string>& p, const Parametros& params,
                       const std::string& texto) {
    const bool get = metodo == "GET";
    const bool post = metodo == "POST";
    auto cuerpo = [&texto]() { return texto.empty() ? Json::object() : Json::parse(texto); };

    if (p.size() == 1 && p[0] == "salud" && get) return ok({{"ok", true}, {"juego", "poke3"}, {"version", "3.0"}});
    if (p.size() == 1 && p[0] == "historial" && get) return historial();

    if (!p.empty() && p[0] == "batallas") {
        if (p.size() == 1 && post) return crearBatalla(cuerpo());
        if (p.size() >= 2 && !idValido(p[1])) return error(404, "Batalla no encontrada", "no_encontrado");
        if (p.size() == 2 && get) return estadoBatalla(p[1]);
        if (p.size() == 3 && p[2] == "accion" && post) return accion(p[1], cuerpo());
        if (p.size() == 3 && p[2] == "reemplazo" && post) return reemplazo(p[1], cuerpo());
    }

    if (!p.empty() && p[0] == "aventura") {
        if (p.size() == 1 && get) return obtenerAventura(jugadorDe(Json::object(), params));
        if (p.size() == 1 && post) return crearAventura(cuerpo());
        if (p.size() == 2 && post) {
            if (p[1] == "combate") return combateAventura(cuerpo());
            if (p[1] == "abandonar") return abandonarAventura(cuerpo());
            if (p[1] == "evolucionar" || p[1] == "movimientos" || p[1] == "recompensa" || p[1] == "primero") {
                return cambioAventura(p[1], cuerpo());
            }
        }
    }
    std::string camino = "/api";
    for (const auto& parte : p) camino += "/" + parte;
    return error(404, "Ruta no encontrada: " + metodo + " " + camino, "no_encontrado");
}

std::string Api::jugadorDe(const Json& cuerpo, const Parametros& params) {
    std::string j = cuerpo.is_object() ? cuerpo.value("jugador", std::string()) : std::string();
    if (j.empty()) {
        auto it = params.find("jugador");
        if (it != params.end()) j = it->second;
    }
    if (j.empty()) throw ErrorDatosInvalidos("Falta el nombre del jugador");
    return j;
}

// ---------------------------------------------------------------------------
// Partidas en memoria
// ---------------------------------------------------------------------------
std::string Api::guardarPartida(std::unique_ptr<Batalla> b, const std::string& prefijo, const std::string& aventura) {
    limpiarPartidasViejas();
    // Id corto y dificil de adivinar: contador + numero aleatorio.
    const std::string id = prefijo + std::to_string(++contador_) + "x" + std::to_string(std::random_device{}() % 100000);
    Partida& p = partidas_[id];
    p.batalla = std::move(b);
    p.aventura = aventura;
    p.ultimoUso = std::chrono::steady_clock::now();
    return id;
}

Api::Partida& Api::buscarPartida(const std::string& id) {
    auto it = partidas_.find(id);
    if (it == partidas_.end()) throw ErrorNoEncontrado("La batalla '" + id + "' no existe (¿se reinició el juego?)");
    it->second.ultimoUso = std::chrono::steady_clock::now();
    return it->second;
}

void Api::limpiarPartidasViejas() {
    const auto ahora = std::chrono::steady_clock::now();
    // Al borrar un combate de aventura sin terminar, la aventura vuelve a su
    // ultimo guardado (si no, quedaria "en combate" para siempre).
    auto borrar = [this](std::map<std::string, Partida>::iterator it) {
        if (!it->second.aventura.empty() && !it->second.registrada) {
            try { aventuras_.volverAlGuardado(it->second.aventura); } catch (const ErrorJuego&) {}
        }
        return partidas_.erase(it);
    };
    for (auto it = partidas_.begin(); it != partidas_.end();) {
        if (ahora - it->second.ultimoUso > DURACION_MAXIMA) it = borrar(it);
        else ++it;
    }
    while (partidas_.size() >= MAX_PARTIDAS_ABIERTAS) {
        auto masVieja = partidas_.begin();
        for (auto it = partidas_.begin(); it != partidas_.end(); ++it) {
            if (it->second.ultimoUso < masVieja->second.ultimoUso) masVieja = it;
        }
        borrar(masVieja);
    }
}

void Api::descartarCombatesDe(const std::string& jugador) {
    for (auto it = partidas_.begin(); it != partidas_.end();) {
        if (it->second.aventura == jugador && !it->second.registrada) it = partidas_.erase(it);
        else ++it;
    }
}

Json Api::estadoDe(Partida& p, const std::string& id) {
    if (!p.estadoFinal.is_null()) return p.estadoFinal;
    return json::estadoBatalla(*p.batalla, id);
}

void Api::alTerminar(Partida& p, Json& respuesta) {
    if (p.registrada || p.batalla->fase() != Fase::Terminada) return;
    registro_.registrar(*p.batalla, p.aventura.empty() ? "" : "aventura");
    p.registrada = true;
    if (p.aventura.empty()) return;

    // El estado se guarda ANTES de devolver el equipo: despues la batalla ya
    // no tiene al jugador y no podria describirse.
    p.estadoFinal = respuesta["estado"];
    Aventura& a = aventuras_.obtener(p.aventura);
    const ResultadoCombate r = a.terminarCombate(*p.batalla);
    aventuras_.guardar(a);
    respuesta["resultado"] = json::resultadoCombate(r);
    respuesta["aventura"] = json::estadoAventura(a);
}

// ---------------------------------------------------------------------------
// Batallas rapidas
// ---------------------------------------------------------------------------
Respuesta Api::crearBatalla(const Json& cuerpo) {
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
        j2 = std::make_unique<EntrenadorCPU>(nombre2, std::move(equipo2), Mochila::inicial(), EstrategiaIA::crear(d));
    } else {
        j2 = std::make_unique<EntrenadorHumano>(nombre2, std::move(equipo2), Mochila::inicial());
    }
    auto batalla = std::make_unique<Batalla>(std::move(j1), std::move(j2), modo);
    const Json eventos = json::aJson(batalla->historial());

    std::lock_guard<std::mutex> candado(mutex_);
    const std::string id = guardarPartida(std::move(batalla), "b", "");
    return ok({{"estado", json::estadoBatalla(*partidas_[id].batalla, id)}, {"eventos", eventos}}, 201);
}

Respuesta Api::estadoBatalla(const std::string& id) {
    std::lock_guard<std::mutex> candado(mutex_);
    return ok({{"estado", estadoDe(buscarPartida(id), id)}});
}

Respuesta Api::accion(const std::string& id, const Json& cuerpo) {
    const int lado = json::campo<int>(cuerpo, "lado");
    std::lock_guard<std::mutex> candado(mutex_);
    Partida& p = buscarPartida(id);
    std::vector<Evento> eventos;
    if (json::campo<std::string>(cuerpo, "tipo") == "rendirse") {
        eventos = p.batalla->rendirse(lado);
    } else {
        eventos = p.batalla->registrarAccion(lado, json::accionDesdeJson(cuerpo));
    }
    Json respuesta = {{"estado", json::estadoBatalla(*p.batalla, id)}, {"eventos", json::aJson(eventos)}};
    alTerminar(p, respuesta);
    return ok(respuesta);
}

Respuesta Api::reemplazo(const std::string& id, const Json& cuerpo) {
    const int lado = json::campo<int>(cuerpo, "lado");
    const int pokemon = json::campo<int>(cuerpo, "pokemon");
    std::lock_guard<std::mutex> candado(mutex_);
    Partida& p = buscarPartida(id);
    const auto eventos = p.batalla->registrarReemplazo(lado, pokemon);
    return ok({{"estado", json::estadoBatalla(*p.batalla, id)}, {"eventos", json::aJson(eventos)}});
}

Respuesta Api::historial() {
    return ok({{"partidas", registro_.listar()}, {"jugadores", registro_.estadisticas()}});
}

// ---------------------------------------------------------------------------
// Aventura
// ---------------------------------------------------------------------------
Respuesta Api::obtenerAventura(const std::string& jugador) {
    std::lock_guard<std::mutex> candado(mutex_);
    // Que no exista no es un error: es una jugadora nueva.
    if (!aventuras_.existe(jugador)) return ok({{"aventura", nullptr}});
    return ok({{"aventura", json::estadoAventura(aventuras_.obtener(jugador))}});
}

Respuesta Api::crearAventura(const Json& cuerpo) {
    const std::string jugador = jugadorDe(cuerpo, {});
    const Json lista = cuerpo.value("equipo", Json());
    if (!lista.is_array() || lista.empty() || lista.size() > 3) throw ErrorDatosInvalidos("La aventura empieza con 1 a 3 Pokémon");
    Equipo equipo;
    for (const auto& p : lista) {
        equipo.agregar(std::make_unique<Pokemon>(json::pokemonDesdeJson(p), Aventura::NIVEL_INICIAL));
    }
    std::lock_guard<std::mutex> candado(mutex_);
    descartarCombatesDe(jugador);
    Aventura& a = aventuras_.crear(std::make_unique<Aventura>(jugador, std::move(equipo)));
    return ok({{"aventura", json::estadoAventura(a)}}, 201);
}

Respuesta Api::combateAventura(const Json& cuerpo) {
    const std::string jugador = jugadorDe(cuerpo, {});
    const Json lista = cuerpo.value("rival", Json());
    if (!lista.is_array()) throw ErrorDatosInvalidos("Falta el equipo del líder");
    std::vector<DatosPokemon> rival;
    for (const auto& p : lista) rival.push_back(json::pokemonDesdeJson(p));

    std::lock_guard<std::mutex> candado(mutex_);
    Aventura& a = aventuras_.obtener(jugador);
    auto batalla = a.iniciarCombate(rival);
    const Json eventos = json::aJson(batalla->historial());
    const std::string id = guardarPartida(std::move(batalla), "a", a.jugador());
    return ok({{"estado", json::estadoBatalla(*partidas_[id].batalla, id)}, {"eventos", eventos}}, 201);
}

// Evolucionar, cambiar movimientos, recompensa y orden siguen el mismo
// patron: buscar la aventura, aplicar el cambio (el motor valida), guardar.
Respuesta Api::cambioAventura(const std::string& que, const Json& c) {
    const std::string jugador = jugadorDe(c, {});
    std::lock_guard<std::mutex> candado(mutex_);
    Aventura& a = aventuras_.obtener(jugador);
    if (que == "evolucionar") {
        a.evolucionar(json::campo<int>(c, "indice"), json::pokemonDesdeJson(c.value("pokemon", Json())));
    } else if (que == "movimientos") {
        a.cambiarMovimientos(json::campo<int>(c, "indice"), json::movimientosDesdeJson(c.value("movimientos", Json())));
    } else if (que == "recompensa") {
        const Json p = c.value("pokemon", Json());
        if (p.is_null()) a.rechazarRecompensa();
        else a.aceptarRecompensa(json::pokemonDesdeJson(p));
    } else {
        a.ponerPrimero(json::campo<int>(c, "indice"));
    }
    aventuras_.guardar(a);
    return ok({{"aventura", json::estadoAventura(a)}});
}

Respuesta Api::abandonarAventura(const Json& cuerpo) {
    const std::string jugador = jugadorDe(cuerpo, {});
    std::lock_guard<std::mutex> candado(mutex_);
    Aventura& actual = aventuras_.obtener(jugador);
    descartarCombatesDe(actual.jugador());
    Aventura& a = aventuras_.volverAlGuardado(jugador);
    return ok({{"aventura", json::estadoAventura(a)}});
}

} // namespace poke
