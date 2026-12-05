#pragma once
// ---------------------------------------------------------------------------
// Generador de numeros aleatorios del juego.
//
// Se envuelve std::mt19937 en una clase por dos razones:
//  1. Toda la batalla usa la MISMA fuente de azar, y se pasa por referencia.
//  2. Se puede crear con una semilla fija. En las pruebas eso hace que la
//     batalla sea reproducible: misma semilla = mismos criticos y fallos.
// ---------------------------------------------------------------------------
#include <random>
#include <cstdint>

namespace poke {

class Aleatorio {
public:
    Aleatorio() : gen_(std::random_device{}()) {}
    explicit Aleatorio(std::uint32_t semilla) : gen_(semilla) {}

    // Entero en [minimo, maximo], ambos incluidos.
    int entero(int minimo, int maximo) {
        return std::uniform_int_distribution<int>(minimo, maximo)(gen_);
    }
    // true con probabilidad porcentaje/100.
    bool probabilidad(int porcentaje) {
        if (porcentaje <= 0) return false;
        if (porcentaje >= 100) return true;
        return entero(1, 100) <= porcentaje;
    }
    // true con probabilidad 1/n.
    bool unoEn(int n) { return entero(1, n) == 1; }

private:
    std::mt19937 gen_;
};

} // namespace poke
