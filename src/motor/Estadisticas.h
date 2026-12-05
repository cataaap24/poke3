#pragma once
// ---------------------------------------------------------------------------
// Estadisticas base (las de la especie, vienen de la PokeAPI) y las
// estadisticas reales del Pokemon segun su nivel.
// ---------------------------------------------------------------------------
namespace poke {

struct Estadisticas {
    int ps = 0;          // puntos de salud (vida)
    int ataque = 0;
    int defensa = 0;
    int ataqueEsp = 0;
    int defensaEsp = 0;
    int velocidad = 0;
};

// Formula oficial (generacion 3 en adelante) con IV = 31, EV = 0 y
// naturaleza neutra, que es lo justo para que dos jugadores compitan con
// las mismas condiciones:
//   PS    = floor((2*Base + 31) * Nivel / 100) + Nivel + 10
//   Otros = floor((2*Base + 31) * Nivel / 100) + 5
// En C++ la division entre enteros ya trunca, por eso no hace falta floor.
inline Estadisticas calcularEstadisticas(const Estadisticas& base, int nivel) {
    auto otra = [nivel](int b) { return (2 * b + 31) * nivel / 100 + 5; };
    Estadisticas e;
    e.ps = (2 * base.ps + 31) * nivel / 100 + nivel + 10;
    e.ataque = otra(base.ataque);
    e.defensa = otra(base.defensa);
    e.ataqueEsp = otra(base.ataqueEsp);
    e.defensaEsp = otra(base.defensaEsp);
    e.velocidad = otra(base.velocidad);
    return e;
}

} // namespace poke
