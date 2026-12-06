#pragma once
// ---------------------------------------------------------------------------
// Reglas de experiencia.
//
// Curva "medio rapida" de los juegos: para llegar al nivel n hacen falta n^3
// puntos en total (nivel 10 = 1000, nivel 50 = 125000).
//
// Experiencia por derrotar a un Pokemon (formula de la generacion 5):
//
//   exp = (Base * Nd / 5) * ((2*Nd + 10) / (Nd + Ng + 10))^2.5 + 1
//
//   Base = experiencia base de la especie (dato de la PokeAPI)
//   Nd   = nivel del derrotado, Ng = nivel del ganador
//
// El segundo factor premia derrotar a alguien de mas nivel que tu y da
// poco por abusar de los debiles. Luego se multiplica por 1.5 (combate
// contra entrenador) y por un multiplicador del modo aventura para que el
// ritmo de subida no obligue a repetir combates.
// ---------------------------------------------------------------------------
namespace poke {

class Experiencia {
public:
    Experiencia() = delete;

    static constexpr int NIVEL_MAXIMO = 100;

    static int paraNivel(int nivel);
    static int porDerrota(int expBaseDerrotado, int nivelDerrotado, int nivelGanador, double multiplicador = 1.0);
};

} // namespace poke
