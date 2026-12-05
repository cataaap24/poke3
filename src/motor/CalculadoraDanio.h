#pragma once
// ---------------------------------------------------------------------------
// Calculo de dano con la formula de los juegos (generacion 5 en adelante,
// simplificada: sin clima, objetos equipados ni cambios de estadisticas).
//
//   base  = ((2*Nivel/5 + 2) * Poder * A / D) / 50 + 2
//   dano  = base * aleatorio(0.85..1.00) * STAB * efectividad * critico * quemadura
//
//   A, D  = Ataque y Defensa si el movimiento es fisico,
//           Ataque Esp. y Defensa Esp. si es especial.
//   STAB  = 1.5 si el atacante es del mismo tipo que el movimiento
//           ("Same Type Attack Bonus": un Charizard con Lanzallamas pega mas).
//   critico = 1.5
//   quemadura = 0.5 si el atacante esta quemado y el movimiento es fisico
// ---------------------------------------------------------------------------
#include "Pokemon.h"
#include "Aleatorio.h"

namespace poke {

struct ResultadoDanio {
    int danio = 0;
    double efectividad = 1.0;
    bool critico = false;
    bool stab = false;
};

// Clase con solo metodos static: agrupa funciones relacionadas que no
// necesitan guardar estado. No se crean objetos de esta clase.
class CalculadoraDanio {
public:
    CalculadoraDanio() = delete;

    // ¿El ataque acierta? (precision 0 = nunca falla)
    static bool impacta(const Movimiento& mov, Aleatorio& azar);

    // Dano real de un golpe (con criticos y factor aleatorio).
    static ResultadoDanio calcular(const Pokemon& atacante, const Pokemon& defensor,
                                   const Movimiento& mov, Aleatorio& azar);

    // Dano promedio esperado, ya multiplicado por la probabilidad de
    // acertar. Lo usa la IA para comparar movimientos sin tirar dados.
    static double danioEsperado(const Pokemon& atacante, const Pokemon& defensor, const Movimiento& mov);

    static int probabilidadCriticoEn(int nivelCritico); // devuelve n de "1 en n"

private:
    static double danioBase(const Pokemon& atacante, const Pokemon& defensor, const Movimiento& mov);
    static double multiplicadorFijo(const Pokemon& atacante, const Pokemon& defensor,
                                    const Movimiento& mov, double& efectividadOut, bool& stabOut);
};

} // namespace poke
