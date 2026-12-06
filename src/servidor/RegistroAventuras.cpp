#include "RegistroAventuras.h"
#include "Serializacion.h"
#include "Excepciones.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>

namespace poke {

RegistroAventuras::RegistroAventuras(std::filesystem::path ruta) : ruta_(std::move(ruta)) {
    std::ifstream f(ruta_);
    if (!f) return;
    try {
        nlohmann::json j = nlohmann::json::parse(f);
        if (j.is_object()) guardadas_ = std::move(j);
    } catch (const nlohmann::json::exception& e) {
        std::cerr << "Aviso: no se pudo leer " << ruta_.string() << " (" << e.what() << ")\n";
    }
}

std::string RegistroAventuras::clave(const std::string& jugador) {
    std::string k = jugador;
    // Solo letras ASCII a minusculas: "Cata" y "cata" son la misma aventura.
    std::transform(k.begin(), k.end(), k.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return k;
}

bool RegistroAventuras::existe(const std::string& jugador) const {
    const std::string k = clave(jugador);
    return activas_.count(k) > 0 || guardadas_.contains(k);
}

Aventura& RegistroAventuras::obtener(const std::string& jugador) {
    const std::string k = clave(jugador);
    auto it = activas_.find(k);
    if (it != activas_.end()) return *it->second;
    if (!guardadas_.contains(k)) throw ErrorNoEncontrado("No hay una aventura guardada para " + jugador);
    try {
        auto a = json::cargarAventura(guardadas_.at(k));
        return *(activas_[k] = std::move(a));
    } catch (const nlohmann::json::exception&) {
        throw ErrorDatosInvalidos("La aventura guardada de " + jugador + " está dañada");
    }
}

Aventura& RegistroAventuras::crear(std::unique_ptr<Aventura> nueva) {
    const std::string k = clave(nueva->jugador());
    Aventura& ref = *nueva;
    activas_[k] = std::move(nueva);
    guardar(ref);
    return ref;
}

void RegistroAventuras::guardar(const Aventura& a) {
    if (a.enCombate()) return; // en combate el equipo esta prestado: se conserva la foto anterior
    guardadas_[clave(a.jugador())] = json::guardarAventura(a);
    escribirArchivo();
}

Aventura& RegistroAventuras::volverAlGuardado(const std::string& jugador) {
    activas_.erase(clave(jugador));
    return obtener(jugador);
}

void RegistroAventuras::escribirArchivo() const {
    const auto temporal = ruta_.string() + ".tmp";
    {
        std::ofstream f(temporal);
        if (!f) return;
        f << guardadas_.dump(2);
    }
    std::error_code ec;
    std::filesystem::rename(temporal, ruta_, ec);
    if (ec) std::cerr << "Aviso: no se pudo guardar la aventura (" << ec.message() << ")\n";
}

} // namespace poke
