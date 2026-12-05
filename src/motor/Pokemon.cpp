#include "Pokemon.h"
#include "Excepciones.h"

#include <algorithm>

namespace poke {

namespace {
void validarBase(int valor, const char* campo, const std::string& nombre) {
    // En los juegos reales ninguna estadistica base pasa de 255.
    if (valor < 1 || valor > 255) {
        throw ErrorDatosInvalidos(std::string("Estadística '") + campo + "' fuera de rango en " + nombre);
    }
}
} // namespace

Pokemon::Pokemon(const DatosPokemon& d, int nivel)
    : id_(d.id), nombre_(d.nombre), tipos_(d.tipos), nivel_(nivel), stats_(), vida_(0) {
    if (id_ < 1) throw ErrorDatosInvalidos("Id de Pokémon inválido");
    if (nombre_.empty() || nombre_.size() > 40) throw ErrorDatosInvalidos("Nombre de Pokémon inválido");
    if (tipos_.empty() || tipos_.size() > 2) throw ErrorDatosInvalidos(nombre_ + " debe tener uno o dos tipos");
    if (nivel_ < 1 || nivel_ > 100) throw ErrorDatosInvalidos("Nivel inválido");
    if (d.movimientos.empty() || d.movimientos.size() > MAX_MOVIMIENTOS)
        throw ErrorDatosInvalidos(nombre_ + " debe tener entre 1 y 4 movimientos");

    validarBase(d.base.ps, "ps", nombre_);
    validarBase(d.base.ataque, "ataque", nombre_);
    validarBase(d.base.defensa, "defensa", nombre_);
    validarBase(d.base.ataqueEsp, "ataqueEsp", nombre_);
    validarBase(d.base.defensaEsp, "defensaEsp", nombre_);
    validarBase(d.base.velocidad, "velocidad", nombre_);

    stats_ = calcularEstadisticas(d.base, nivel_);
    vida_ = stats_.ps;

    movimientos_.reserve(d.movimientos.size());
    for (const auto& m : d.movimientos) {
        movimientos_.emplace_back(m); // construye el Movimiento (y lo valida) dentro del vector
    }
}

bool Pokemon::tieneTipo(Tipo t) const {
    return std::find(tipos_.begin(), tipos_.end(), t) != tipos_.end();
}

int Pokemon::recibirDanio(int cantidad) {
    if (cantidad <= 0 || debilitado()) return 0;
    int aplicado = std::min(cantidad, vida_);
    vida_ -= aplicado;
    if (vida_ == 0) estado_.reset(); // un Pokemon debilitado pierde su estado alterado
    return aplicado;
}

int Pokemon::curar(int cantidad) {
    if (cantidad <= 0 || debilitado()) return 0;
    int antes = vida_;
    vida_ = std::min(vida_ + cantidad, stats_.ps);
    return vida_ - antes;
}

void Pokemon::revivir(int porcentaje) {
    if (!debilitado()) return;
    vida_ = std::max(1, stats_.ps * porcentaje / 100);
}

bool Pokemon::sinPP() const {
    return std::all_of(movimientos_.begin(), movimientos_.end(),
                       [](const Movimiento& m) { return m.agotado(); });
}

bool Pokemon::aplicarEstado(TipoEstado tipo, Aleatorio& azar) {
    if (tipo == TipoEstado::Ninguno || debilitado() || estado_) return false;
    if (EstadoAlterado::esInmune(tipo, tipos_)) return false;
    estado_ = EstadoAlterado::crear(tipo, azar);
    return estado_ != nullptr;
}

int Pokemon::velocidadEfectiva() const {
    double mod = estado_ ? estado_->modificadorVelocidad() : 1.0;
    return static_cast<int>(stats_.velocidad * mod);
}

std::ostream& operator<<(std::ostream& os, const Pokemon& p) {
    os << p.nombre_ << " Nv." << p.nivel_ << " (";
    for (size_t i = 0; i < p.tipos_.size(); ++i) {
        os << (i ? "/" : "") << nombreDeTipo(p.tipos_[i]);
    }
    os << ") PS " << p.vida_ << "/" << p.stats_.ps;
    if (p.estado_) os << " [" << p.estado_->nombre() << "]";
    return os;
}

} // namespace poke
