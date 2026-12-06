#include "Servidor.h"

#include <httplib.h>

#include <iostream>

namespace poke {

Servidor::Servidor(std::filesystem::path rutaWeb, Api& api) : api_(api), http_(std::make_unique<httplib::Server>()) {
    http_->set_payload_max_length(1024 * 1024); // 1 MB: un equipo de 6 ocupa unos pocos KB

    if (!http_->set_mount_point("/", rutaWeb.string())) {
        std::cerr << "Aviso: no se encontro la carpeta web en " << rutaWeb.string() << "\n";
    }
    // Sin cache: si editas el HTML o el JS, al recargar ves el cambio.
    http_->set_file_request_handler([](const httplib::Request&, httplib::Response& res) {
        res.set_header("Cache-Control", "no-store");
    });

    // Todas las rutas /api/... van a la Api. req.target incluye la consulta
    // (?jugador=Cata) tal como llego, y la Api la decodifica.
    auto aLaApi = [this](const httplib::Request& req, httplib::Response& res) {
        const Respuesta r = api_.atender(req.method, req.target, req.body);
        res.status = r.estado;
        res.set_content(r.cuerpo.dump(), "application/json; charset=utf-8");
    };
    http_->Get(R"(/api/.*)", aLaApi);
    http_->Post(R"(/api/.*)", aLaApi);
}

Servidor::~Servidor() = default;

int Servidor::abrir(int puertoInicial, int intentos) {
    for (int p = puertoInicial; p < puertoInicial + intentos; ++p) {
        if (http_->bind_to_port("127.0.0.1", p)) return p;
    }
    return -1;
}

void Servidor::escuchar() { http_->listen_after_bind(); }

} // namespace poke
