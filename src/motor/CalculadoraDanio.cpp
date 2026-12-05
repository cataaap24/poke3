#include "CalculadoraDanio.h"

#include <algorithm>
#include <cmath>

namespace poke {

bool CalculadoraDanio::impacta(const Movimiento& mov, Aleatorio& azar) {
    int precision = mov.datos().precision;
    if (precision == 0) return true;
    return azar.probabilidad(precision);
}

int CalculadoraDanio::probabilidadCriticoEn(int nivelCritico) {
    if (nivelCritico <= 0) return 24;
    if (nivelCritico == 1) return 8;
    if (nivelCritico == 2) return 2;
    return 1;
}

double CalculadoraDanio::danioBase(const Pokemon& atk, const Pokemon& def, const Movimiento& mov) {
    const bool fisico = mov.datos().categoria == Categoria::Fisico;
    const int a = fisico ? atk.stats().ataque : atk.stats().ataqueEsp;
    const int d = fisico ? def.stats().defensa : def.stats().defensaEsp;
    // long long: con nivel 100, poder 250 y ataque alto el producto
    // intermedio puede pasar del limite de int en algunos compiladores.
    const long long factorNivel = 2LL * atk.nivel() / 5 + 2;
    const long long base = (factorNivel * mov.datos().poder * a / std::max(1, d)) / 50 + 2;
    return static_cast<double>(base);
}

double CalculadoraDanio::multiplicadorFijo(const Pokemon& atk, const Pokemon& def, const Movimiento& mov,
                                           double& efectividadOut, bool& stabOut) {
    efectividadOut = efectividad(mov.tipo(), def.tipos());
    stabOut = mov.tipo() != Tipo::Ninguno && atk.tieneTipo(mov.tipo());
    double m = efectividadOut * (stabOut ? 1.5 : 1.0);
    if (mov.datos().categoria == Categoria::Fisico && atk.estado()) {
        m *= atk.estado()->modificadorAtaqueFisico(); // polimorfismo: solo la quemadura devuelve 0.5
    }
    return m;
}

ResultadoDanio CalculadoraDanio::calcular(const Pokemon& atk, const Pokemon& def, const Movimiento& mov,
                                          Aleatorio& azar) {
    ResultadoDanio r;
    const double multiplicador = multiplicadorFijo(atk, def, mov, r.efectividad, r.stab);
    if (r.efectividad == 0.0) return r; // inmune: 0 de dano

    r.critico = azar.unoEn(probabilidadCriticoEn(mov.datos().nivelCritico));
    const double aleatorio = azar.entero(85, 100) / 100.0;
    double total = danioBase(atk, def, mov) * aleatorio * multiplicador * (r.critico ? 1.5 : 1.0);
    r.danio = std::max(1, static_cast<int>(std::floor(total)));
    return r;
}

double CalculadoraDanio::danioEsperado(const Pokemon& atk, const Pokemon& def, const Movimiento& mov) {
    double eff = 1.0;
    bool stab = false;
    const double multiplicador = multiplicadorFijo(atk, def, mov, eff, stab);
    if (eff == 0.0) return 0.0;
    const double acierto = mov.datos().precision == 0 ? 1.0 : mov.datos().precision / 100.0;
    // 0.925 es el promedio del factor aleatorio (0.85..1.00).
    return danioBase(atk, def, mov) * 0.925 * multiplicador * acierto;
}

} // namespace poke
