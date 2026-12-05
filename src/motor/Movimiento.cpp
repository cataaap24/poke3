#include "Movimiento.h"
#include "Excepciones.h"

namespace poke {

std::string claveDeEstado(TipoEstado e) {
    switch (e) {
        case TipoEstado::Quemadura:   return "burn";
        case TipoEstado::Paralisis:   return "paralysis";
        case TipoEstado::Veneno:      return "poison";
        case TipoEstado::Sueno:       return "sleep";
        case TipoEstado::Congelacion: return "freeze";
        case TipoEstado::Ninguno:     break;
    }
    return "none";
}

TipoEstado estadoDesdeClave(const std::string& k) {
    if (k == "burn") return TipoEstado::Quemadura;
    if (k == "paralysis") return TipoEstado::Paralisis;
    if (k == "poison" || k == "toxic") return TipoEstado::Veneno;
    if (k == "sleep") return TipoEstado::Sueno;
    if (k == "freeze") return TipoEstado::Congelacion;
    return TipoEstado::Ninguno; // confusion, etc. no se modelan
}

Movimiento::Movimiento(DatosMovimiento datos) : datos_(std::move(datos)), ppActual_(0) {
    // Validar en el constructor garantiza que nunca exista un Movimiento
    // invalido: si el objeto existe, sus datos tienen sentido.
    if (datos_.nombre.empty()) throw ErrorDatosInvalidos("Movimiento sin nombre");
    if (datos_.poder <= 0 || datos_.poder > 250)
        throw ErrorDatosInvalidos("Poder inválido en " + datos_.nombre);
    if (datos_.precision < 0 || datos_.precision > 100)
        throw ErrorDatosInvalidos("Precisión inválida en " + datos_.nombre);
    if (datos_.pp <= 0 || datos_.pp > 64)
        throw ErrorDatosInvalidos("PP inválidos en " + datos_.nombre);
    if (datos_.probEfecto < 0 || datos_.probEfecto > 100)
        throw ErrorDatosInvalidos("Probabilidad de efecto inválida en " + datos_.nombre);
    if (datos_.drenaje < -100 || datos_.drenaje > 100)
        throw ErrorDatosInvalidos("Drenaje inválido en " + datos_.nombre);
    if (datos_.prioridad < -7 || datos_.prioridad > 5)
        throw ErrorDatosInvalidos("Prioridad inválida en " + datos_.nombre);
    ppActual_ = datos_.pp;
}

Movimiento Movimiento::forcejeo() {
    DatosMovimiento d;
    d.id = 165;
    d.nombre = "Forcejeo";
    d.tipo = Tipo::Ninguno; // golpea neutro a todos, incluso a Fantasma
    d.categoria = Categoria::Fisico;
    d.poder = 50;
    d.precision = 0;        // nunca falla
    d.pp = 1;
    d.drenaje = 0;          // su retroceso es especial (1/4 de la vida maxima), lo maneja la batalla
    Movimiento m(d);
    m.esForcejeo_ = true;
    return m;
}

void Movimiento::usar() {
    if (esForcejeo_) return;
    if (ppActual_ > 0) --ppActual_;
}

} // namespace poke
