#pragma once
// ---------------------------------------------------------------------------
// Los 18 tipos de Pokemon y la tabla de efectividad.
//
// En la version original cada tipo era una subclase (PokemonFuego,
// PokemonAgua...). Con 18 tipos, y Pokemon que tienen dos tipos a la vez
// (Charizard es Fuego/Volador), la herencia ya no sirve para modelar esto:
// harian falta cientos de clases. El tipo es un DATO del Pokemon, no un
// comportamiento distinto, asi que se modela con un enum y una tabla.
// La herencia se usa en el motor donde si hay comportamiento distinto
// (estados alterados, objetos, acciones, entrenadores, IA).
// ---------------------------------------------------------------------------
#include <string>
#include <vector>

namespace poke {

// enum class (y no enum a secas) para que Tipo::Fuego no se convierta
// solo a int ni choque con otros nombres.
enum class Tipo {
    Normal, Fuego, Agua, Planta, Electrico, Hielo, Lucha, Veneno, Tierra,
    Volador, Psiquico, Bicho, Roca, Fantasma, Dragon, Siniestro, Acero, Hada,
    Ninguno // usado por Forcejeo, que no tiene tipo
};

constexpr int NUM_TIPOS = 18;

// "fire" -> Tipo::Fuego. La PokeAPI entrega los tipos en ingles.
Tipo tipoDesdeClave(const std::string& clave);
// Tipo::Fuego -> "fire" (para devolver los datos al navegador)
std::string claveDeTipo(Tipo t);
// Tipo::Fuego -> "Fuego" (para los mensajes de la batalla)
std::string nombreDeTipo(Tipo t);

// Multiplicador de un ataque de tipo 'ataque' contra un Pokemon con un tipo.
double efectividad(Tipo ataque, Tipo defensa);
// Contra un Pokemon de uno o dos tipos se multiplican: 2 x 2 = 4, 2 x 0.5 = 1.
double efectividad(Tipo ataque, const std::vector<Tipo>& defensa);

} // namespace poke
