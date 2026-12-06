// ---------------------------------------------------------------------------
// Punto de entrada: busca la carpeta web, abre el servidor en
// http://localhost:8080 y abre el navegador.
//
// Opciones:
//   --puerto 9000       usar otro puerto
//   --sin-navegador     no abrir el navegador automaticamente
// ---------------------------------------------------------------------------
#include "Servidor.h"
#include "AlmacenArchivos.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#ifndef POKE3_RUTA_WEB
#define POKE3_RUTA_WEB "web"
#endif

namespace fs = std::filesystem;

namespace {

// La carpeta web puede estar junto al ejecutable, en la carpeta actual o en
// la ruta del proyecto que CMake grabo al compilar (caso de CLion, que
// ejecuta desde cmake-build-debug).
fs::path buscarCarpetaWeb(const char* argv0) {
    std::error_code ec;
    const fs::path candidatos[] = {
        fs::path(argv0).parent_path() / "web",
        fs::current_path(ec) / "web",
        fs::path(POKE3_RUTA_WEB),
    };
    for (const auto& c : candidatos) {
        if (fs::exists(c / "index.html", ec)) return fs::absolute(c, ec);
    }
    return {};
}

void abrirNavegador(const std::string& url) {
#if defined(_WIN32)
    const std::string comando = "start \"\" \"" + url + "\"";
#elif defined(__APPLE__)
    const std::string comando = "open \"" + url + "\" >/dev/null 2>&1 &";
#else
    const std::string comando = "xdg-open \"" + url + "\" >/dev/null 2>&1 &";
#endif
    if (std::system(comando.c_str()) != 0) {
        std::cout << "Abre esta direccion en tu navegador: " << url << "\n";
    }
}

} // namespace

int main(int argc, char* argv[]) {
    int puerto = 8080;
    bool navegador = true;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--puerto" && i + 1 < argc) {
            try { puerto = std::stoi(argv[++i]); } catch (...) { std::cerr << "Puerto invalido\n"; return 1; }
        } else if (arg == "--sin-navegador") {
            navegador = false;
        } else {
            std::cerr << "Opcion desconocida: " << arg << "\nUso: poke3 [--puerto N] [--sin-navegador]\n";
            return 1;
        }
    }

    const fs::path web = buscarCarpetaWeb(argv[0]);
    if (web.empty()) {
        std::cerr << "No se encontro la carpeta 'web' con index.html.\n"
                     "Ejecuta el programa desde la carpeta del proyecto.\n";
        return 1;
    }
    // El historial y las aventuras se guardan en la carpeta del proyecto
    // (junto a web/) como partidas.json y aventuras.json.
    poke::AlmacenArchivos almacen(web.parent_path());
    poke::Api api(almacen);
    poke::Servidor servidor(web, api);
    const int abierto = servidor.abrir(puerto);
    if (abierto < 0) {
        std::cerr << "No se pudo abrir ningun puerto entre " << puerto << " y " << puerto + 9 << ".\n";
        return 1;
    }

    const std::string url = "http://localhost:" + std::to_string(abierto);
    std::cout << "=============================================\n"
              << "   POKE3 listo en " << url << "\n"
              << "   Interfaz: " << web.string() << "\n"
              << "   Cierra esta ventana para apagar el juego.\n"
              << "=============================================\n";
    if (navegador) abrirNavegador(url);
    servidor.escuchar();
    return 0;
}
