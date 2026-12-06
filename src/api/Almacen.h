#pragma once
// ---------------------------------------------------------------------------
// Almacen: donde se guardan el historial y las aventuras.
//
// Es una interfaz (clase abstracta pura). Los registros solo saben "leer" y
// "escribir" textos por clave, sin saber donde terminan:
//   - AlmacenArchivos:  archivos .json en la carpeta del proyecto (CLion).
//   - AlmacenNavegador: localStorage del navegador (version WebAssembly).
//   - AlmacenMemoria:   en memoria, para las pruebas.
// Cambiar donde se guarda = pasar otro objeto, sin tocar los registros.
// ---------------------------------------------------------------------------
#include <map>
#include <optional>
#include <string>

namespace poke {

class Almacen {
public:
    virtual ~Almacen() = default;
    virtual std::optional<std::string> leer(const std::string& clave) const = 0;
    virtual void escribir(const std::string& clave, const std::string& contenido) = 0;
};

class AlmacenMemoria : public Almacen {
public:
    std::optional<std::string> leer(const std::string& clave) const override {
        auto it = datos_.find(clave);
        if (it == datos_.end()) return std::nullopt;
        return it->second;
    }
    void escribir(const std::string& clave, const std::string& contenido) override { datos_[clave] = contenido; }

private:
    std::map<std::string, std::string> datos_;
};

} // namespace poke
