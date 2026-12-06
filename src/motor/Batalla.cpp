#include "Batalla.h"
#include "Excepciones.h"
#include "Experiencia.h"

#include <algorithm>

namespace poke {

std::string claveDeEvento(TipoEvento t) {
    switch (t) {
        case TipoEvento::Inicio:     return "inicio";
        case TipoEvento::Turno:      return "turno";
        case TipoEvento::Mensaje:    return "mensaje";
        case TipoEvento::Ataque:     return "ataque";
        case TipoEvento::Danio:      return "danio";
        case TipoEvento::Fallo:      return "fallo";
        case TipoEvento::Curacion:   return "curacion";
        case TipoEvento::Estado:     return "estado";
        case TipoEvento::Debilitado: return "debilitado";
        case TipoEvento::Cambio:     return "cambio";
        case TipoEvento::Objeto:     return "objeto";
        case TipoEvento::Experiencia: return "experiencia";
        case TipoEvento::Nivel:      return "nivel";
        case TipoEvento::Fin:        return "fin";
    }
    return "mensaje";
}

std::string claveDeFase(Fase f) {
    switch (f) {
        case Fase::EsperandoAcciones:  return "acciones";
        case Fase::EsperandoReemplazo: return "reemplazo";
        case Fase::Terminada:          return "terminada";
    }
    return "acciones";
}

std::string claveDeModo(Modo m) { return m == Modo::ContraCPU ? "cpu" : "local"; }

// ---------------------------------------------------------------------------
// Construccion
// ---------------------------------------------------------------------------
Batalla::Batalla(std::unique_ptr<Entrenador> j1, std::unique_ptr<Entrenador> j2, Modo modo,
                 std::optional<std::uint32_t> semilla, OpcionesBatalla opciones)
    : entrenadores_{{std::move(j1), std::move(j2)}},
      modo_(modo),
      opciones_(opciones),
      azar_(semilla ? Aleatorio(*semilla) : Aleatorio()) {
    if (!entrenadores_[0] || !entrenadores_[1]) throw ErrorDatosInvalidos("Faltan entrenadores");

    Evento inicio;
    inicio.tipo = TipoEvento::Inicio;
    inicio.texto = "¡Comienza el combate entre " + entrenadores_[0]->nombre() + " y " +
                   entrenadores_[1]->nombre() + "!";
    emitir(inicio);
    for (int lado = 0; lado < 2; ++lado) entrarPokemon(lado, 0);
}

// ---------------------------------------------------------------------------
// Consultas
// ---------------------------------------------------------------------------
void Batalla::validarLado(int lado) const {
    if (lado != 0 && lado != 1) throw ErrorAccionInvalida("Jugador inválido: debe ser 0 o 1");
}

const Entrenador& Batalla::entrenador(int lado) const {
    validarLado(lado);
    if (!entrenadores_[lado]) throw ErrorEstadoBatalla("Ese entrenador ya salió de la batalla");
    return *entrenadores_[lado];
}

Entrenador& Batalla::entrenadorMut(int lado) {
    validarLado(lado);
    if (!entrenadores_[lado]) throw ErrorEstadoBatalla("Ese entrenador ya salió de la batalla");
    return *entrenadores_[lado];
}

std::unique_ptr<Entrenador> Batalla::devolverEntrenador(int lado) {
    validarLado(lado);
    if (fase_ != Fase::Terminada) throw ErrorEstadoBatalla("La batalla todavía no termina");
    if (!entrenadores_[lado]) throw ErrorEstadoBatalla("Ese entrenador ya fue devuelto");
    return std::move(entrenadores_[lado]); // el arreglo queda con nullptr en ese lado
}

bool Batalla::necesitaAccion(int lado) const {
    validarLado(lado);
    return fase_ == Fase::EsperandoAcciones && !entrenadores_[lado]->esCPU() && !pendientes_[lado];
}

bool Batalla::necesitaReemplazo(int lado) const {
    validarLado(lado);
    return fase_ == Fase::EsperandoReemplazo && reemplazoPendiente_[lado];
}

std::vector<Evento> Batalla::eventosDesde(size_t inicio) const {
    return std::vector<Evento>(historial_.begin() + static_cast<long>(inicio), historial_.end());
}

// ---------------------------------------------------------------------------
// Ayudantes que usan las acciones (por eso son friend)
// ---------------------------------------------------------------------------
void Batalla::emitir(Evento e) { historial_.push_back(std::move(e)); }

int Batalla::infligirDanio(int lado, int cantidad, const std::string& texto, double efectividad, bool critico) {
    Equipo& eq = entrenadorMut(lado).equipo();
    Pokemon& p = eq.activo();
    int aplicado = p.recibirDanio(cantidad);

    Evento e;
    e.tipo = TipoEvento::Danio;
    e.texto = texto;
    e.lado = lado;
    e.indice = eq.indiceActivo();
    e.vida = p.vida();
    e.vidaMax = p.vidaMaxima();
    e.efectividad = efectividad;
    e.critico = critico;
    emitir(e);

    if (p.debilitado()) {
        Evento d;
        d.tipo = TipoEvento::Debilitado;
        d.texto = "¡" + p.nombre() + " se ha debilitado!";
        d.lado = lado;
        d.indice = eq.indiceActivo();
        emitir(d);
        if (opciones_.ladoConExperiencia == rival(lado)) repartirExperiencia(rival(lado), p);
    }
    return aplicado;
}

// "Repartir experiencia" de los juegos modernos: el que esta peleando recibe
// todo y el resto del equipo en pie recibe la mitad.
void Batalla::repartirExperiencia(int ladoGanador, const Pokemon& derrotado) {
    Equipo& eq = entrenadorMut(ladoGanador).equipo();
    for (int i = 0; i < eq.tamano(); ++i) {
        Pokemon& p = eq.en(i);
        if (p.debilitado() || p.nivel() >= Experiencia::NIVEL_MAXIMO) continue;
        int exp = Experiencia::porDerrota(derrotado.expBase(), derrotado.nivel(), p.nivel(),
                                          opciones_.multiplicadorExperiencia);
        if (i != eq.indiceActivo()) exp = std::max(1, exp / 2);
        const std::vector<int> niveles = p.ganarExperiencia(exp);

        Evento e;
        e.tipo = TipoEvento::Experiencia;
        e.lado = ladoGanador;
        e.indice = i;
        e.cantidad = exp;
        e.nivel = niveles.empty() ? p.nivel() : niveles.front() - 1;
        e.progreso = niveles.empty() ? p.progresoNivel() : 1.0;
        e.texto = p.nombre() + " ganó " + std::to_string(exp) + " puntos de experiencia.";
        emitir(e);
        for (size_t k = 0; k < niveles.size(); ++k) {
            Evento n;
            n.tipo = TipoEvento::Nivel;
            n.lado = ladoGanador;
            n.indice = i;
            n.nivel = niveles[k];
            n.vida = p.vida();
            n.vidaMax = p.vidaMaxima();
            n.progreso = (k + 1 == niveles.size()) ? p.progresoNivel() : 1.0;
            n.texto = "¡" + p.nombre() + " subió al nivel " + std::to_string(niveles[k]) + "!";
            emitir(n);
        }
    }
}

void Batalla::entrarPokemon(int lado, int indice) {
    Entrenador& ent = entrenadorMut(lado);
    if (indice != ent.equipo().indiceActivo()) ent.equipo().cambiarActivo(indice);
    const Pokemon& p = ent.equipo().activo();
    Evento e;
    e.tipo = TipoEvento::Cambio;
    e.texto = ent.nombre() + " envía a " + p.nombre() + ".";
    e.lado = lado;
    e.indice = indice;
    e.vida = p.vida();
    e.vidaMax = p.vidaMaxima();
    emitir(e);
}

// ---------------------------------------------------------------------------
// Comandos
// ---------------------------------------------------------------------------
std::vector<Evento> Batalla::registrarAccion(int lado, std::unique_ptr<Accion> accion) {
    validarLado(lado);
    if (fase_ == Fase::Terminada) throw ErrorEstadoBatalla("La batalla ya terminó");
    if (fase_ != Fase::EsperandoAcciones) throw ErrorEstadoBatalla("Primero hay que escoger qué Pokémon entra");
    if (entrenadores_[lado]->esCPU()) throw ErrorEstadoBatalla("Ese jugador lo controla la CPU");
    if (pendientes_[lado]) throw ErrorEstadoBatalla(entrenadores_[lado]->nombre() + " ya escogió su accion");
    if (!accion) throw ErrorAccionInvalida("Acción vacía");

    accion->validar(*this, lado); // si no es valida lanza y no se guarda nada
    const size_t inicio = historial_.size();
    pendientes_[lado] = std::move(accion);

    pedirAccionesCPU();
    if (pendientes_[0] && pendientes_[1]) resolverTurno();
    return eventosDesde(inicio);
}

std::vector<Evento> Batalla::registrarReemplazo(int lado, int indicePokemon) {
    validarLado(lado);
    if (fase_ != Fase::EsperandoReemplazo || !reemplazoPendiente_[lado]) {
        throw ErrorEstadoBatalla("No hace falta escoger un reemplazo ahora");
    }
    const Equipo& eq = entrenadores_[lado]->equipo();
    if (!eq.puedeEntrar(indicePokemon)) {
        throw ErrorAccionInvalida("Ese Pokémon no puede entrar al combate");
    }
    const size_t inicio = historial_.size();
    entrarPokemon(lado, indicePokemon);
    reemplazoPendiente_[lado] = false;
    if (!reemplazoPendiente_[0] && !reemplazoPendiente_[1]) fase_ = Fase::EsperandoAcciones;
    return eventosDesde(inicio);
}

std::vector<Evento> Batalla::rendirse(int lado) {
    validarLado(lado);
    if (fase_ == Fase::Terminada) throw ErrorEstadoBatalla("La batalla ya terminó");
    const size_t inicio = historial_.size();
    ganador_ = rival(lado);
    fase_ = Fase::Terminada;
    Evento e;
    e.tipo = TipoEvento::Fin;
    e.lado = ganador_;
    e.texto = entrenadores_[lado]->nombre() + " se ha rendido. ¡" + entrenadores_[ganador_]->nombre() + " gana!";
    emitir(e);
    return eventosDesde(inicio);
}

void Batalla::pedirAccionesCPU() {
    for (int lado = 0; lado < 2; ++lado) {
        if (pendientes_[lado] || !entrenadores_[lado]->esCPU()) continue;
        std::unique_ptr<Accion> a = entrenadores_[lado]->decidirAccion(*this, lado, azar_);
        // Red de seguridad: si la IA propusiera algo invalido, ataca con el
        // primer movimiento disponible en vez de colgar la batalla.
        try {
            if (!a) throw ErrorAccionInvalida("La IA no decidió");
            a->validar(*this, lado);
        } catch (const ErrorJuego&) {
            a = std::make_unique<AccionAtacar>(-1);
            const auto& movs = entrenadores_[lado]->equipo().activo().movimientos();
            for (size_t i = 0; i < movs.size(); ++i) {
                if (!movs[i].agotado()) { a = std::make_unique<AccionAtacar>(static_cast<int>(i)); break; }
            }
        }
        pendientes_[lado] = std::move(a);
    }
}

// ---------------------------------------------------------------------------
// Resolucion del turno
// ---------------------------------------------------------------------------
void Batalla::resolverTurno() {
    ++turno_;
    Evento t;
    t.tipo = TipoEvento::Turno;
    t.texto = "Turno " + std::to_string(turno_);
    emitir(t);

    // Orden: prioridad mayor primero; empate -> mas veloz; empate -> moneda.
    // Se calcula ANTES de ejecutar (la velocidad del inicio del turno).
    struct Orden { int lado; int prioridad; int velocidad; int moneda; };
    std::array<Orden, 2> orden;
    for (int lado = 0; lado < 2; ++lado) {
        orden[lado] = {lado, pendientes_[lado]->prioridad(*this, lado),
                       entrenadores_[lado]->equipo().activo().velocidadEfectiva(), azar_.entero(0, 1000)};
    }
    std::sort(orden.begin(), orden.end(), [](const Orden& a, const Orden& b) {
        if (a.prioridad != b.prioridad) return a.prioridad > b.prioridad;
        if (a.velocidad != b.velocidad) return a.velocidad > b.velocidad;
        return a.moneda > b.moneda;
    });

    for (const Orden& o : orden) {
        // Se mueve la accion fuera del arreglo: queda "consumida".
        std::unique_ptr<Accion> accion = std::move(pendientes_[o.lado]);
        accion->ejecutar(*this, o.lado);
        if (verificarFin()) break;
    }
    pendientes_ = {};

    if (fase_ != Fase::Terminada) {
        efectosFinDeTurno();
        if (!verificarFin()) prepararSiguienteFase();
    }
}

void Batalla::efectosFinDeTurno() {
    for (int lado = 0; lado < 2; ++lado) {
        Pokemon& p = entrenadorMut(lado).equipo().activo();
        if (p.debilitado() || !p.estado()) continue;
        int danio = p.estado()->danioFinDeTurno(p); // virtual: cada estado sabe cuanto quita
        if (danio <= 0) continue;
        std::string texto = p.tipoEstado() == TipoEstado::Quemadura
                                ? "¡" + p.nombre() + " se resiente de la quemadura!"
                                : "¡El veneno resta PS a " + p.nombre() + "!";
        infligirDanio(lado, danio, texto);
        if (verificarFin()) return;
    }
}

bool Batalla::verificarFin() {
    if (fase_ == Fase::Terminada) return true;
    const bool cae0 = entrenadores_[0]->equipo().todosDebilitados();
    const bool cae1 = entrenadores_[1]->equipo().todosDebilitados();
    if (!cae0 && !cae1) return false;

    fase_ = Fase::Terminada;
    Evento e;
    e.tipo = TipoEvento::Fin;
    if (cae0 && cae1) {
        ganador_ = EMPATE;
        e.texto = "¡Los dos equipos han caído! Es un empate.";
    } else {
        ganador_ = cae0 ? 1 : 0;
        e.texto = "¡" + entrenadores_[ganador_]->nombre() + " ha ganado el combate!";
    }
    e.lado = ganador_;
    emitir(e);
    return true;
}

void Batalla::prepararSiguienteFase() {
    bool falta = false;
    for (int lado = 0; lado < 2; ++lado) {
        const Equipo& eq = entrenadores_[lado]->equipo();
        reemplazoPendiente_[lado] = eq.activo().debilitado() && eq.vivos() > 0;
        falta = falta || reemplazoPendiente_[lado];
    }
    fase_ = falta ? Fase::EsperandoReemplazo : Fase::EsperandoAcciones;
    if (falta) resolverReemplazosAutomaticos();
}

void Batalla::resolverReemplazosAutomaticos() {
    for (int lado = 0; lado < 2; ++lado) {
        if (!reemplazoPendiente_[lado]) continue;
        const int indice = entrenadores_[lado]->elegirReemplazo(*this, lado, azar_);
        if (indice < 0) continue; // lo escoge un humano desde la interfaz
        const Equipo& eq = entrenadores_[lado]->equipo();
        int elegido = indice;
        if (!eq.puedeEntrar(elegido)) { // red de seguridad
            for (int i = 0; i < eq.tamano(); ++i) if (eq.puedeEntrar(i)) { elegido = i; break; }
        }
        entrarPokemon(lado, elegido);
        reemplazoPendiente_[lado] = false;
    }
    if (!reemplazoPendiente_[0] && !reemplazoPendiente_[1]) fase_ = Fase::EsperandoAcciones;
}

} // namespace poke
