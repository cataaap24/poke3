#pragma once
// ---------------------------------------------------------------------------
// Servidor HTTP local (version nativa, la que corres desde CLion).
//
// Es solo un adaptador: sirve la carpeta web/ y le pasa cada peticion /api/...
// a la clase Api, que tiene toda la logica. La version de GitHub Pages usa
// la misma Api compilada a WebAssembly, sin este archivo.
//
// Solo escucha en 127.0.0.1: el juego es local y nadie de la red puede
// conectarse a tu computador a traves de el.
// ---------------------------------------------------------------------------
#include "Api.h"

#include <filesystem>
#include <memory>

namespace httplib { class Server; }

namespace poke {

class Servidor {
public:
    Servidor(std::filesystem::path rutaWeb, Api& api);
    ~Servidor(); // definido en el .cpp, donde httplib::Server ya esta completo

    // Intenta el puerto pedido y los siguientes si estan ocupados.
    // Devuelve el puerto que logro abrir, o -1.
    int abrir(int puertoInicial, int intentos = 10);
    void escuchar(); // bloquea hasta que se cierre el programa

private:
    Api& api_;
    std::unique_ptr<httplib::Server> http_;
};

} // namespace poke
