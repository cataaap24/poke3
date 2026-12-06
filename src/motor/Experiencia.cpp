#include "Experiencia.h"

#include <algorithm>
#include <cmath>

namespace poke {

int Experiencia::paraNivel(int nivel) {
    nivel = std::clamp(nivel, 1, NIVEL_MAXIMO);
    if (nivel == 1) return 0;
    return nivel * nivel * nivel;
}

int Experiencia::porDerrota(int expBase, int nivelDerrotado, int nivelGanador, double multiplicador) {
    const double a = std::max(1, expBase) * nivelDerrotado / 5.0;
    const double f = std::pow((2.0 * nivelDerrotado + 10.0) / (nivelDerrotado + nivelGanador + 10.0), 2.5);
    const double total = (std::floor(a * f) + 1.0) * 1.5 * multiplicador;
    return std::max(1, static_cast<int>(total));
}

} // namespace poke
