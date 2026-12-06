#include "AlmacenArchivos.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace poke {

std::optional<std::string> AlmacenArchivos::leer(const std::string& clave) const {
    std::ifstream f(ruta(clave));
    if (!f) return std::nullopt; // primera vez: aun no existe
    std::ostringstream contenido;
    contenido << f.rdbuf();
    return contenido.str();
}

void AlmacenArchivos::escribir(const std::string& clave, const std::string& contenido) {
    // Se escribe en un archivo temporal y luego se renombra: si el programa
    // se cierra a mitad de la escritura, el archivo bueno no se pierde.
    const auto destino = ruta(clave);
    const auto temporal = destino.string() + ".tmp";
    {
        std::ofstream f(temporal);
        if (!f) {
            std::cerr << "Aviso: no se pudo escribir " << temporal << "\n";
            return;
        }
        f << contenido;
    }
    std::error_code ec;
    std::filesystem::rename(temporal, destino, ec);
    if (ec) std::cerr << "Aviso: no se pudo guardar " << destino.string() << " (" << ec.message() << ")\n";
}

} // namespace poke
