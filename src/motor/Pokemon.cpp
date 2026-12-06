#include "Pokemon.h"
#include "Excepciones.h"
#include "Experiencia.h"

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

// ---------------------------------------------------------------------------
// Construccion y validacion
// ---------------------------------------------------------------------------
void Pokemon::validar(const DatosPokemon& d) {
    if (d.id < 1) throw ErrorDatosInvalidos("Id de Pokémon inválido");
    if (d.nombre.empty() || d.nombre.size() > 40) throw ErrorDatosInvalidos("Nombre de Pokémon inválido");
    if (d.tipos.empty() || d.tipos.size() > 2) throw ErrorDatosInvalidos(d.nombre + " debe tener uno o dos tipos");
    validarBase(d.base.ps, "ps", d.nombre);
    validarBase(d.base.ataque, "ataque", d.nombre);
    validarBase(d.base.defensa, "defensa", d.nombre);
    validarBase(d.base.ataqueEsp, "ataqueEsp", d.nombre);
    validarBase(d.base.defensaEsp, "defensaEsp", d.nombre);
    validarBase(d.base.velocidad, "velocidad", d.nombre);
    if (d.expBase < 1 || d.expBase > 700) throw ErrorDatosInvalidos("Experiencia base inválida en " + d.nombre);
    if (d.nivelEvolucion < 0 || d.nivelEvolucion > 100) throw ErrorDatosInvalidos("Nivel de evolución inválido en " + d.nombre);
    if (d.idEvolucion < 0) throw ErrorDatosInvalidos("Evolución inválida en " + d.nombre);
}

std::vector<Movimiento> Pokemon::crearMovimientos(const std::vector<DatosMovimiento>& lista, const std::string& nombre) {
    if (lista.empty() || lista.size() > MAX_MOVIMIENTOS) {
        throw ErrorDatosInvalidos(nombre + " debe tener entre 1 y 4 movimientos");
    }
    std::vector<Movimiento> movs;
    movs.reserve(lista.size());
    for (const auto& m : lista) {
        for (const auto& otro : movs) {
            if (m.id != 0 && otro.datos().id == m.id) throw ErrorDatosInvalidos(nombre + " no puede repetir " + m.nombre);
        }
        movs.emplace_back(m); // construye el Movimiento (y lo valida) dentro del vector
    }
    return movs;
}

Pokemon::Pokemon(const DatosPokemon& d, int nivel, int experiencia)
    : id_(d.id), nombre_(d.nombre), tipos_(d.tipos), base_(d.base), expBase_(d.expBase),
      nivelEvolucion_(d.nivelEvolucion), idEvolucion_(d.idEvolucion), variocolor_(d.variocolor),
      nivel_(nivel), exp_(0), stats_(), vida_(0) {
    validar(d);
    if (nivel_ < 1 || nivel_ > Experiencia::NIVEL_MAXIMO) throw ErrorDatosInvalidos("Nivel inválido");

    // La experiencia debe corresponder al nivel: ni menos de lo que exige,
    // ni lo suficiente para el siguiente.
    const int minimo = Experiencia::paraNivel(nivel_);
    const int siguiente = Experiencia::paraNivel(nivel_ + 1);
    exp_ = experiencia < 0 ? minimo : experiencia;
    if (exp_ < minimo || (nivel_ < Experiencia::NIVEL_MAXIMO && exp_ >= siguiente)) {
        throw ErrorDatosInvalidos("La experiencia de " + nombre_ + " no corresponde a su nivel");
    }

    recalcularEstadisticas();
    vida_ = stats_.ps;
    movimientos_ = crearMovimientos(d.movimientos, nombre_);
}

void Pokemon::recalcularEstadisticas() { stats_ = calcularEstadisticas(base_, nivel_); }

DatosPokemon Pokemon::datos() const {
    DatosPokemon d;
    d.id = id_;
    d.nombre = nombre_;
    d.tipos = tipos_;
    d.base = base_;
    d.expBase = expBase_;
    d.nivelEvolucion = nivelEvolucion_;
    d.idEvolucion = idEvolucion_;
    d.variocolor = variocolor_;
    for (const auto& m : movimientos_) d.movimientos.push_back(m.datos());
    return d;
}

bool Pokemon::tieneTipo(Tipo t) const {
    return std::find(tipos_.begin(), tipos_.end(), t) != tipos_.end();
}

// ---------------------------------------------------------------------------
// Experiencia, nivel y evolucion
// ---------------------------------------------------------------------------
double Pokemon::progresoNivel() const {
    if (nivel_ >= Experiencia::NIVEL_MAXIMO) return 1.0;
    const int desde = Experiencia::paraNivel(nivel_);
    const int hasta = Experiencia::paraNivel(nivel_ + 1);
    return static_cast<double>(exp_ - desde) / (hasta - desde);
}

std::vector<int> Pokemon::ganarExperiencia(int cantidad) {
    std::vector<int> niveles;
    if (cantidad <= 0 || nivel_ >= Experiencia::NIVEL_MAXIMO) return niveles;
    exp_ = std::min(exp_ + cantidad, Experiencia::paraNivel(Experiencia::NIVEL_MAXIMO));
    while (nivel_ < Experiencia::NIVEL_MAXIMO && exp_ >= Experiencia::paraNivel(nivel_ + 1)) {
        const int vidaMaxAntes = stats_.ps;
        ++nivel_;
        recalcularEstadisticas();
        // Como en los juegos: los PS que gana el maximo tambien se suman a la
        // vida actual (si no esta debilitado).
        if (!debilitado()) vida_ += stats_.ps - vidaMaxAntes;
        niveles.push_back(nivel_);
    }
    return niveles;
}

bool Pokemon::puedeEvolucionar() const {
    return idEvolucion_ > 0 && nivelEvolucion_ > 0 && nivel_ >= nivelEvolucion_;
}

void Pokemon::evolucionar(const DatosPokemon& nueva) {
    if (!puedeEvolucionar()) throw ErrorAccionInvalida(nombre_ + " todavía no puede evolucionar");
    if (nueva.id != idEvolucion_) throw ErrorAccionInvalida(nombre_ + " no evoluciona en esa especie");
    validar(nueva);

    const int danio = stats_.ps - vida_;
    id_ = nueva.id;
    nombre_ = nueva.nombre;
    tipos_ = nueva.tipos;
    base_ = nueva.base;
    expBase_ = nueva.expBase;
    nivelEvolucion_ = nueva.nivelEvolucion;
    idEvolucion_ = nueva.idEvolucion;
    recalcularEstadisticas();
    vida_ = debilitado() ? 0 : std::max(1, stats_.ps - danio);
    // Los movimientos y el variocolor se conservan: es el mismo Pokemon.
}

// ---------------------------------------------------------------------------
// Vida
// ---------------------------------------------------------------------------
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

void Pokemon::restaurar() {
    vida_ = stats_.ps;
    estado_.reset();
    for (auto& m : movimientos_) m.restaurarPP();
}

// ---------------------------------------------------------------------------
// Movimientos y estado
// ---------------------------------------------------------------------------
bool Pokemon::sinPP() const {
    return std::all_of(movimientos_.begin(), movimientos_.end(),
                       [](const Movimiento& m) { return m.agotado(); });
}

void Pokemon::cambiarMovimientos(const std::vector<DatosMovimiento>& nuevos) {
    // Se construye la lista nueva completa ANTES de reemplazar la vieja: si
    // un movimiento es invalido se lanza la excepcion y el Pokemon queda
    // exactamente como estaba (garantia fuerte ante excepciones).
    std::vector<Movimiento> lista = crearMovimientos(nuevos, nombre_);
    movimientos_ = std::move(lista);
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
