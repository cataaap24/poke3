#include "Tipos.h"
#include "Excepciones.h"

#include <array>

namespace poke {

namespace {

struct InfoTipo {
    const char* clave;   // como lo llama la PokeAPI
    const char* nombre;  // como se muestra en el juego
};

const std::array<InfoTipo, NUM_TIPOS> INFO = {{
    {"normal", "Normal"},     {"fire", "Fuego"},      {"water", "Agua"},
    {"grass", "Planta"},      {"electric", "Eléctrico"}, {"ice", "Hielo"},
    {"fighting", "Lucha"},    {"poison", "Veneno"},   {"ground", "Tierra"},
    {"flying", "Volador"},    {"psychic", "Psíquico"}, {"bug", "Bicho"},
    {"rock", "Roca"},         {"ghost", "Fantasma"},  {"dragon", "Dragón"},
    {"dark", "Siniestro"},    {"steel", "Acero"},     {"fairy", "Hada"},
}};

// Tabla de efectividad (generacion 6 en adelante).
// Fila = tipo del ataque, columna = tipo del defensor, en el orden del enum.
// Se guarda multiplicada por 2 para usar enteros: 0 = inmune, 1 = poco
// eficaz (x0.5), 2 = normal (x1), 4 = super eficaz (x2).
//                       Nor Fue Agu Pla Ele Hie Luc Ven Tie Vol Psi Bic Roc Fan Dra Sin Ace Had
const int TABLA[NUM_TIPOS][NUM_TIPOS] = {
    /* Normal    */ {     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  1,  0,  2,  2,  1,  2 },
    /* Fuego     */ {     2,  1,  1,  4,  2,  4,  2,  2,  2,  2,  2,  4,  1,  2,  1,  2,  4,  2 },
    /* Agua      */ {     2,  4,  1,  1,  2,  2,  2,  2,  4,  2,  2,  2,  4,  2,  1,  2,  2,  2 },
    /* Planta    */ {     2,  1,  4,  1,  2,  2,  2,  1,  4,  1,  2,  1,  4,  2,  1,  2,  1,  2 },
    /* Electrico */ {     2,  2,  4,  1,  1,  2,  2,  2,  0,  4,  2,  2,  2,  2,  1,  2,  2,  2 },
    /* Hielo     */ {     2,  1,  1,  4,  2,  1,  2,  2,  4,  4,  2,  2,  2,  2,  4,  2,  1,  2 },
    /* Lucha     */ {     4,  2,  2,  2,  2,  4,  2,  1,  2,  1,  1,  1,  4,  0,  2,  4,  4,  1 },
    /* Veneno    */ {     2,  2,  2,  4,  2,  2,  2,  1,  1,  2,  2,  2,  1,  1,  2,  2,  0,  4 },
    /* Tierra    */ {     2,  4,  2,  1,  4,  2,  2,  4,  2,  0,  2,  1,  4,  2,  2,  2,  4,  2 },
    /* Volador   */ {     2,  2,  2,  4,  1,  2,  4,  2,  2,  2,  2,  4,  1,  2,  2,  2,  1,  2 },
    /* Psiquico  */ {     2,  2,  2,  2,  2,  2,  4,  4,  2,  2,  1,  2,  2,  2,  2,  0,  1,  2 },
    /* Bicho     */ {     2,  1,  2,  4,  2,  2,  1,  1,  2,  1,  4,  2,  2,  1,  2,  4,  1,  1 },
    /* Roca      */ {     2,  4,  2,  2,  2,  4,  1,  2,  1,  4,  2,  4,  2,  2,  2,  2,  1,  2 },
    /* Fantasma  */ {     0,  2,  2,  2,  2,  2,  2,  2,  2,  2,  4,  2,  2,  4,  2,  1,  2,  2 },
    /* Dragon    */ {     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  4,  2,  1,  0 },
    /* Siniestro */ {     2,  2,  2,  2,  2,  2,  1,  2,  2,  2,  4,  2,  2,  4,  2,  1,  2,  1 },
    /* Acero     */ {     2,  1,  1,  2,  1,  4,  2,  2,  2,  2,  2,  2,  4,  2,  2,  2,  1,  4 },
    /* Hada      */ {     2,  1,  2,  2,  2,  2,  4,  1,  2,  2,  2,  2,  2,  2,  4,  4,  1,  2 },
};

int indice(Tipo t) { return static_cast<int>(t); }

} // namespace

Tipo tipoDesdeClave(const std::string& clave) {
    for (int i = 0; i < NUM_TIPOS; ++i) {
        if (clave == INFO[i].clave) return static_cast<Tipo>(i);
    }
    throw ErrorDatosInvalidos("Tipo desconocido: '" + clave + "'");
}

std::string claveDeTipo(Tipo t) {
    if (t == Tipo::Ninguno) return "none";
    return INFO[indice(t)].clave;
}

std::string nombreDeTipo(Tipo t) {
    if (t == Tipo::Ninguno) return "???";
    return INFO[indice(t)].nombre;
}

double efectividad(Tipo ataque, Tipo defensa) {
    if (ataque == Tipo::Ninguno || defensa == Tipo::Ninguno) return 1.0;
    return TABLA[indice(ataque)][indice(defensa)] / 2.0;
}

double efectividad(Tipo ataque, const std::vector<Tipo>& defensa) {
    double total = 1.0;
    for (Tipo t : defensa) total *= efectividad(ataque, t);
    return total;
}

} // namespace poke
