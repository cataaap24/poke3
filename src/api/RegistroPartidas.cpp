#include "RegistroPartidas.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

namespace poke {

namespace {
std::string fechaActual() {
    const std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    std::ostringstream os;
    os << std::put_time(&local, "%Y-%m-%d %H:%M");
    return os.str();
}
} // namespace

RegistroPartidas::RegistroPartidas(Almacen& almacen, std::string clave) : almacen_(almacen), clave_(std::move(clave)) {
    cargar();
}

void RegistroPartidas::cargar() {
    const auto texto = almacen_.leer(clave_);
    if (!texto) return; // primera vez: aun no hay nada guardado
    try {
        nlohmann::json j = nlohmann::json::parse(*texto);
        if (j.is_array()) partidas_ = std::move(j);
    } catch (const nlohmann::json::exception& e) {
        // Un archivo danado no debe impedir jugar: se empieza de cero.
        std::cerr << "Aviso: no se pudo leer el historial (" << e.what() << ")\n";
    }
}

void RegistroPartidas::guardar() const { almacen_.escribir(clave_, partidas_.dump(2)); }

void RegistroPartidas::registrar(const Batalla& b, const std::string& modo) {
    nlohmann::json jugadores = nlohmann::json::array();
    for (int lado = 0; lado < 2; ++lado) {
        const Entrenador& ent = b.entrenador(lado);
        nlohmann::json equipo = nlohmann::json::array();
        for (int i = 0; i < ent.equipo().tamano(); ++i) {
            const Pokemon& p = ent.equipo().en(i);
            equipo.push_back({{"id", p.id()}, {"nombre", p.nombre()}, {"debilitado", p.debilitado()}});
        }
        jugadores.push_back({{"nombre", ent.nombre()}, {"cpu", ent.esCPU()}, {"equipo", equipo}});
    }
    std::string ganador = "Empate";
    if (b.ganador() == 0 || b.ganador() == 1) ganador = b.entrenador(b.ganador()).nombre();

    nlohmann::json resumen = {{"fecha", fechaActual()},
                              {"modo", modo.empty() ? claveDeModo(b.modo()) : modo},
                              {"turnos", b.turno()},
                              {"ganador", ganador},
                              {"ladoGanador", b.ganador()},
                              {"jugadores", jugadores}};

    std::lock_guard<std::mutex> candado(mutex_); // se libera solo al salir del metodo
    partidas_.push_back(resumen);
    while (partidas_.size() > MAX_PARTIDAS) partidas_.erase(partidas_.begin());
    guardar();
}

nlohmann::json RegistroPartidas::listar() const {
    std::lock_guard<std::mutex> candado(mutex_);
    nlohmann::json lista = nlohmann::json::array();
    for (auto it = partidas_.rbegin(); it != partidas_.rend(); ++it) lista.push_back(*it);
    return lista;
}

nlohmann::json RegistroPartidas::estadisticas() const {
    std::lock_guard<std::mutex> candado(mutex_);
    std::map<std::string, std::pair<int, int>> tabla; // nombre -> (victorias, partidas)
    for (const auto& p : partidas_) {
        for (const auto& j : p.value("jugadores", nlohmann::json::array())) {
            const std::string nombre = j.value("nombre", "");
            if (j.value("cpu", false) || nombre.empty()) continue;
            auto& fila = tabla[nombre];
            fila.second++;
            if (p.value("ganador", "") == nombre) fila.first++;
        }
    }
    nlohmann::json lista = nlohmann::json::array();
    for (const auto& [nombre, fila] : tabla) {
        lista.push_back({{"nombre", nombre}, {"victorias", fila.first}, {"partidas", fila.second}});
    }
    return lista;
}

} // namespace poke
