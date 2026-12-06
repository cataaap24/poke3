#pragma once
// ---------------------------------------------------------------------------
// Evento: algo que paso en la batalla ("Pikachu uso Impactrueno",
// "Squirtle perdio 32 PS", "Es super eficaz"...).
//
// La batalla no imprime nada en pantalla (en la version original todo era
// cout dentro de la logica). Aqui solo produce una lista de eventos y la
// interfaz decide como mostrarlos: la web los anima uno por uno, una consola
// podria imprimirlos. Separar la logica de la presentacion es lo que permite
// cambiar la interfaz sin tocar el motor.
// ---------------------------------------------------------------------------
#include <string>

namespace poke {

enum class TipoEvento {
    Inicio,      // empieza la batalla
    Turno,       // empieza un turno nuevo
    Mensaje,     // texto informativo
    Ataque,      // un Pokemon usa un movimiento
    Danio,       // un Pokemon pierde vida
    Fallo,       // el ataque fallo
    Curacion,    // un Pokemon recupera vida (pocion, drenaje, revivir)
    Estado,      // cambia el estado alterado (o se cura)
    Debilitado,  // un Pokemon se debilita
    Cambio,      // entra un Pokemon al combate
    Objeto,      // se usa un objeto de la mochila
    Experiencia, // un Pokemon gana experiencia (modo aventura)
    Nivel,       // un Pokemon sube de nivel
    Fin          // termina la batalla
};

struct Evento {
    TipoEvento tipo = TipoEvento::Mensaje;
    std::string texto;
    int lado = -1;              // 0 = jugador 1, 1 = jugador 2 / CPU, -1 = general
    int indice = -1;            // posicion del Pokemon en su equipo
    int vida = 0;               // vida despues del evento (Danio, Curacion)
    int vidaMax = 0;
    double efectividad = 1.0;   // Danio: 0, 0.25, 0.5, 1, 2, 4
    bool critico = false;
    std::string detalle;        // nombre del movimiento, clave del estado u objeto
    std::string tipoMovimiento; // Ataque: clave del tipo ("fire") para colorear la animacion
    int cantidad = 0;           // Experiencia: puntos ganados
    int nivel = 0;              // Nivel: nivel alcanzado
    double progreso = 0.0;      // Experiencia / Nivel: avance dentro del nivel (0..1)
};

std::string claveDeEvento(TipoEvento t);

} // namespace poke
