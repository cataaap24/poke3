#include "Entrenador.h"
#include "Excepciones.h"

namespace poke {

Entrenador::Entrenador(std::string nombre, Equipo equipo, Mochila mochila)
    : nombre_(std::move(nombre)), equipo_(std::move(equipo)), mochila_(std::move(mochila)) {
    if (nombre_.empty() || nombre_.size() > 20) {
        throw ErrorDatosInvalidos("El nombre del entrenador debe tener entre 1 y 20 caracteres");
    }
    if (equipo_.vacio()) throw ErrorDatosInvalidos(nombre_ + " no tiene ningún Pokémon");
}

EntrenadorCPU::EntrenadorCPU(std::string nombre, Equipo equipo, Mochila mochila, std::unique_ptr<EstrategiaIA> ia)
    : Entrenador(std::move(nombre), std::move(equipo), std::move(mochila)), ia_(std::move(ia)) {
    if (!ia_) throw ErrorDatosInvalidos("La CPU necesita una estrategia");
}

std::unique_ptr<Accion> EntrenadorCPU::decidirAccion(const Batalla& b, int lado, Aleatorio& azar) {
    return ia_->decidir(b, lado, azar);
}

int EntrenadorCPU::elegirReemplazo(const Batalla& b, int lado, Aleatorio& azar) {
    return ia_->elegirReemplazo(b, lado, azar);
}

} // namespace poke
