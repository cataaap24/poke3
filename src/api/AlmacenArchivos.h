#pragma once
// Guarda cada clave como un archivo <clave>.json dentro de una carpeta.
#include "Almacen.h"

#include <filesystem>

namespace poke {

class AlmacenArchivos : public Almacen {
public:
    explicit AlmacenArchivos(std::filesystem::path carpeta) : carpeta_(std::move(carpeta)) {}
    std::optional<std::string> leer(const std::string& clave) const override;
    void escribir(const std::string& clave, const std::string& contenido) override;

private:
    std::filesystem::path ruta(const std::string& clave) const { return carpeta_ / (clave + ".json"); }
    std::filesystem::path carpeta_;
};

} // namespace poke
