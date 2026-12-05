#include "EstadoAlterado.h"
#include "Pokemon.h"

#include <algorithm>

namespace poke {

bool EstadoAlterado::puedeActuar(Pokemon&, Aleatorio&, std::string&) { return true; }
int EstadoAlterado::danioFinDeTurno(const Pokemon&) const { return 0; }

std::unique_ptr<EstadoAlterado> EstadoAlterado::crear(TipoEstado tipo, Aleatorio& azar) {
    switch (tipo) {
        case TipoEstado::Quemadura:   return std::make_unique<Quemadura>();
        case TipoEstado::Paralisis:   return std::make_unique<Paralisis>();
        case TipoEstado::Veneno:      return std::make_unique<Veneno>();
        case TipoEstado::Sueno:       return std::make_unique<Sueno>(azar.entero(1, 3));
        case TipoEstado::Congelacion: return std::make_unique<Congelacion>();
        case TipoEstado::Ninguno:     break;
    }
    return nullptr;
}

bool EstadoAlterado::esInmune(TipoEstado estado, const std::vector<Tipo>& tipos) {
    auto tiene = [&tipos](Tipo t) { return std::find(tipos.begin(), tipos.end(), t) != tipos.end(); };
    switch (estado) {
        case TipoEstado::Quemadura:   return tiene(Tipo::Fuego);
        case TipoEstado::Paralisis:   return tiene(Tipo::Electrico);
        case TipoEstado::Veneno:      return tiene(Tipo::Veneno) || tiene(Tipo::Acero);
        case TipoEstado::Congelacion: return tiene(Tipo::Hielo);
        default:                      return false;
    }
}

int Quemadura::danioFinDeTurno(const Pokemon& p) const {
    return std::max(1, p.vidaMaxima() / 16);
}

bool Paralisis::puedeActuar(Pokemon& p, Aleatorio& azar, std::string& mensaje) {
    if (azar.unoEn(4)) {
        mensaje = p.nombre() + " está paralizado. ¡No se puede mover!";
        return false;
    }
    return true;
}

int Veneno::danioFinDeTurno(const Pokemon& p) const {
    return std::max(1, p.vidaMaxima() / 8);
}

bool Sueno::puedeActuar(Pokemon& p, Aleatorio&, std::string& mensaje) {
    if (turnosRestantes_ > 0) {
        --turnosRestantes_;
        if (turnosRestantes_ == 0) {
            mensaje = "¡" + p.nombre() + " se ha despertado!";
            return true; // se despierta y ataca en el mismo turno
        }
        mensaje = p.nombre() + " está profundamente dormido.";
        return false;
    }
    return true;
}

bool Congelacion::puedeActuar(Pokemon& p, Aleatorio& azar, std::string& mensaje) {
    if (azar.probabilidad(20)) {
        descongelado_ = true;
        mensaje = "¡" + p.nombre() + " se ha descongelado!";
        return true;
    }
    mensaje = p.nombre() + " está congelado.";
    return false;
}

} // namespace poke
