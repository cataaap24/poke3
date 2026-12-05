#include "Accion.h"
#include "Batalla.h"
#include "CalculadoraDanio.h"
#include "Excepciones.h"

#include <algorithm>

namespace poke {

namespace {

std::string mensajeEstado(TipoEstado e, const std::string& nombre) {
    switch (e) {
        case TipoEstado::Quemadura:   return "¡" + nombre + " se ha quemado!";
        case TipoEstado::Paralisis:   return "¡" + nombre + " está paralizado! Quizá no se pueda mover.";
        case TipoEstado::Veneno:      return "¡" + nombre + " ha sido envenenado!";
        case TipoEstado::Sueno:       return "¡" + nombre + " se ha dormido!";
        case TipoEstado::Congelacion: return "¡" + nombre + " ha sido congelado!";
        case TipoEstado::Ninguno:     break;
    }
    return "";
}

std::string textoEfectividad(double eff) {
    if (eff == 0.0) return "No afecta...";
    if (eff > 1.0) return "¡Es súper eficaz!";
    if (eff < 1.0) return "No es muy eficaz...";
    return "";
}

} // namespace

// ===========================================================================
// AccionAtacar
// ===========================================================================
int AccionAtacar::prioridad(const Batalla& b, int lado) const {
    const Pokemon& p = b.entrenador(lado).equipo().activo();
    if (indiceMovimiento_ < 0 || indiceMovimiento_ >= static_cast<int>(p.movimientos().size())) return 0;
    return p.movimientos()[indiceMovimiento_].datos().prioridad;
}

void AccionAtacar::validar(const Batalla& b, int lado) const {
    const Pokemon& p = b.entrenador(lado).equipo().activo();
    if (p.debilitado()) throw ErrorAccionInvalida(p.nombre() + " está debilitado");
    if (p.sinPP()) return; // sin PP cualquier eleccion se convierte en Forcejeo
    if (indiceMovimiento_ < 0 || indiceMovimiento_ >= static_cast<int>(p.movimientos().size())) {
        throw ErrorAccionInvalida(p.nombre() + " no conoce ese movimiento");
    }
    const Movimiento& m = p.movimientos()[indiceMovimiento_];
    if (m.agotado()) throw ErrorAccionInvalida("¡No quedan PP para " + m.nombre() + "!");
}

void AccionAtacar::ejecutar(Batalla& b, int lado) {
    const int ladoRival = Batalla::rival(lado);
    Pokemon& atacante = b.entrenadorMut(lado).equipo().activo();
    Pokemon& defensor = b.entrenadorMut(ladoRival).equipo().activo();
    if (atacante.debilitado()) return; // cayo antes de poder actuar

    // 1. ¿El estado alterado lo deja actuar? (virtual: cada estado decide)
    if (EstadoAlterado* estado = atacante.estado()) {
        std::string mensaje;
        const bool puede = estado->puedeActuar(atacante, b.azar_, mensaje);
        if (estado->terminado()) {
            atacante.curarEstado();
            Evento e;
            e.tipo = TipoEvento::Estado;
            e.lado = lado;
            e.indice = b.entrenador(lado).equipo().indiceActivo();
            e.detalle = "none";
            e.texto = mensaje;
            b.emitir(e);
        } else if (!mensaje.empty()) {
            Evento e;
            e.tipo = TipoEvento::Mensaje;
            e.lado = lado;
            e.texto = mensaje;
            b.emitir(e);
        }
        if (!puede) return;
    }

    // 2. Escoger el movimiento (o Forcejeo si no quedan PP)
    Movimiento forcejeo = Movimiento::forcejeo();
    Movimiento* mov = &forcejeo;
    if (!atacante.sinPP() && indiceMovimiento_ >= 0 &&
        indiceMovimiento_ < static_cast<int>(atacante.movimientos().size()) &&
        !atacante.movimientos()[indiceMovimiento_].agotado()) {
        mov = &atacante.movimientos()[indiceMovimiento_];
    } else {
        Evento e;
        e.tipo = TipoEvento::Mensaje;
        e.lado = lado;
        e.texto = "¡A " + atacante.nombre() + " no le quedan movimientos!";
        b.emitir(e);
    }
    mov->usar();

    Evento ataque;
    ataque.tipo = TipoEvento::Ataque;
    ataque.lado = lado;
    ataque.indice = b.entrenador(lado).equipo().indiceActivo();
    ataque.detalle = mov->nombre();
    ataque.tipoMovimiento = claveDeTipo(mov->tipo());
    ataque.texto = "¡" + atacante.nombre() + " usó " + mov->nombre() + "!";
    b.emitir(ataque);

    if (defensor.debilitado()) {
        Evento e;
        e.tipo = TipoEvento::Fallo;
        e.lado = lado;
        e.texto = "Pero no hay ningún objetivo...";
        b.emitir(e);
        return;
    }

    // 3. Precision
    if (!CalculadoraDanio::impacta(*mov, b.azar_)) {
        Evento e;
        e.tipo = TipoEvento::Fallo;
        e.lado = lado;
        e.texto = "¡El ataque de " + atacante.nombre() + " falló!";
        b.emitir(e);
        return;
    }

    // 4. Dano
    ResultadoDanio r = CalculadoraDanio::calcular(atacante, defensor, *mov, b.azar_);
    if (r.efectividad == 0.0) {
        Evento e;
        e.tipo = TipoEvento::Mensaje;
        e.lado = ladoRival;
        e.texto = "No afecta a " + defensor.nombre() + "...";
        b.emitir(e);
        return;
    }
    std::string texto;
    if (r.critico) texto = "¡Un golpe crítico! ";
    texto += textoEfectividad(r.efectividad);
    if (texto.empty() || texto.back() == ' ') texto += defensor.nombre() + " recibe el golpe.";
    const int aplicado = b.infligirDanio(ladoRival, r.danio, texto, r.efectividad, r.critico);

    // 5. Drenaje (Gigadrenado) o retroceso (Doble Filo, Forcejeo)
    const int drenaje = mov->datos().drenaje;
    if (mov->esForcejeo()) {
        b.infligirDanio(lado, std::max(1, atacante.vidaMaxima() / 4),
                        atacante.nombre() + " también se ha herido.");
    } else if (drenaje > 0 && !atacante.debilitado()) {
        const int curado = atacante.curar(std::max(1, aplicado * drenaje / 100));
        if (curado > 0) {
            Evento e;
            e.tipo = TipoEvento::Curacion;
            e.lado = lado;
            e.indice = b.entrenador(lado).equipo().indiceActivo();
            e.vida = atacante.vida();
            e.vidaMax = atacante.vidaMaxima();
            e.texto = "¡" + atacante.nombre() + " absorbió energía de " + defensor.nombre() + "!";
            b.emitir(e);
        }
    } else if (drenaje < 0 && !atacante.debilitado()) {
        b.infligirDanio(lado, std::max(1, aplicado * -drenaje / 100),
                        atacante.nombre() + " sufre el daño del retroceso.");
    }

    // 6. Efecto secundario (10% de quemar con Lanzallamas, etc.)
    const auto& d = mov->datos();
    if (!defensor.debilitado() && d.efecto != TipoEstado::Ninguno && b.azar_.probabilidad(d.probEfecto)) {
        if (defensor.aplicarEstado(d.efecto, b.azar_)) {
            Evento e;
            e.tipo = TipoEvento::Estado;
            e.lado = ladoRival;
            e.indice = b.entrenador(ladoRival).equipo().indiceActivo();
            e.detalle = claveDeEstado(d.efecto);
            e.texto = mensajeEstado(d.efecto, defensor.nombre());
            b.emitir(e);
        }
    }
}

// ===========================================================================
// AccionCambiar
// ===========================================================================
void AccionCambiar::validar(const Batalla& b, int lado) const {
    const Equipo& eq = b.entrenador(lado).equipo();
    const Pokemon& destino = eq.en(indicePokemon_); // lanza si el indice no existe
    if (indicePokemon_ == eq.indiceActivo()) throw ErrorAccionInvalida(destino.nombre() + " ya está en combate");
    if (destino.debilitado()) throw ErrorAccionInvalida(destino.nombre() + " está debilitado y no puede luchar");
}

void AccionCambiar::ejecutar(Batalla& b, int lado) {
    Equipo& eq = b.entrenadorMut(lado).equipo();
    if (!eq.puedeEntrar(indicePokemon_)) return;
    if (!eq.activo().debilitado()) {
        Evento e;
        e.tipo = TipoEvento::Mensaje;
        e.lado = lado;
        e.texto = "¡" + eq.activo().nombre() + ", vuelve!";
        b.emitir(e);
    }
    b.entrarPokemon(lado, indicePokemon_);
}

// ===========================================================================
// AccionUsarObjeto
// ===========================================================================
void AccionUsarObjeto::validar(const Batalla& b, int lado) const {
    const Entrenador& ent = b.entrenador(lado);
    const Objeto& obj = ent.mochila().objeto(claveObjeto_); // lanza si no existe
    if (ent.mochila().cantidad(claveObjeto_) <= 0) throw ErrorAccionInvalida("No te quedan " + obj.nombre());
    const Pokemon& p = ent.equipo().en(indicePokemon_);
    std::string motivo;
    if (!obj.puedeUsarseEn(p, motivo)) throw ErrorAccionInvalida(motivo);
}

void AccionUsarObjeto::ejecutar(Batalla& b, int lado) {
    Entrenador& ent = b.entrenadorMut(lado);
    const Objeto& obj = ent.mochila().objeto(claveObjeto_);
    Pokemon& p = ent.equipo().en(indicePokemon_);
    std::string motivo;
    if (!obj.puedeUsarseEn(p, motivo)) return;
    ent.mochila().consumir(claveObjeto_);

    Evento uso;
    uso.tipo = TipoEvento::Objeto;
    uso.lado = lado;
    uso.indice = indicePokemon_;
    uso.detalle = claveObjeto_;
    uso.texto = ent.nombre() + " usó " + obj.nombre() + " en " + p.nombre() + ".";
    b.emitir(uso);

    const TipoEstado estadoAntes = p.tipoEstado();
    std::string resultado = obj.usar(p); // virtual: cada objeto hace lo suyo

    Evento e;
    e.lado = lado;
    e.indice = indicePokemon_;
    e.vida = p.vida();
    e.vidaMax = p.vidaMaxima();
    e.texto = resultado;
    if (estadoAntes != TipoEstado::Ninguno && p.tipoEstado() == TipoEstado::Ninguno) {
        e.tipo = TipoEvento::Estado;
        e.detalle = "none";
    } else {
        e.tipo = TipoEvento::Curacion;
    }
    b.emitir(e);
}

} // namespace poke
