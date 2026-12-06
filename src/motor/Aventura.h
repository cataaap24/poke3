#pragma once
// ---------------------------------------------------------------------------
// Modo aventura: un equipo que crece combate tras combate.
//
//   1. Empiezas con un Pokemon inicial a nivel 8.
//   2. Enfrentas 8 lideres en orden. Cada uno usa Pokemon de un tipo y
//      tiene mas nivel, mas Pokemon y mejor estrategia que el anterior.
//   3. Tus Pokemon ganan experiencia, suben de nivel y evolucionan.
//   4. Tras cada victoria se cura el equipo y puedes sumar un Pokemon.
//   5. Si pierdes, se cura el equipo y repites al mismo lider (lo que
//      ganaste de experiencia en la derrota se conserva).
//
// La Aventura es DUENA del equipo entre combates. Durante un combate el
// equipo se presta a la Batalla (se mueve con std::move) y al terminar se
// recupera con Batalla::devolverEntrenador(). Asi nunca hay dos objetos
// creyendose duenos de los mismos Pokemon.
// ---------------------------------------------------------------------------
#include "Batalla.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace poke {

struct EtapaAventura {
    std::string lider;
    std::string titulo;     // "Líder de tipo Roca"
    Tipo tipo;
    int nivel;              // nivel de los Pokemon del lider
    int tamanoEquipo;
    Dificultad dificultad;
};

// Experiencia extra que reciben los Pokemon atrasados despues de un combate.
struct Entrenamiento {
    int indice;
    int experiencia;
    int nivelAntes;
    int nivelDespues;
};

struct ResultadoCombate {
    bool victoria = false;
    bool aventuraCompletada = false;
    bool recompensaDisponible = false;
    std::vector<int> evolucionesPendientes; // indices del equipo que pueden evolucionar
    std::vector<Entrenamiento> entrenamientos;
};

class Aventura {
public:
    static constexpr int NIVEL_INICIAL = 8;
    static constexpr double MULTIPLICADOR_EXP = 3.0;
    // Los Pokemon con mas de esta diferencia por debajo del proximo lider
    // entrenan despues de cada combate y recortan la mitad de la distancia.
    static constexpr int MARGEN_ENTRENAMIENTO = 2;

    static const std::vector<EtapaAventura>& etapas();
    static int numeroEtapas() { return static_cast<int>(etapas().size()); }

    // Aventura nueva con su(s) Pokemon inicial(es).
    Aventura(std::string jugador, Equipo equipo);

    // Aventura cargada de un archivo guardado.
    struct Progreso {
        int etapa = 0;
        int victorias = 0;
        int derrotas = 0;
        bool recompensaPendiente = false;
    };
    Aventura(std::string jugador, Equipo equipo, Progreso progreso);

    Aventura(const Aventura&) = delete;
    Aventura& operator=(const Aventura&) = delete;

    // ---------------- Consultas ----------------
    const std::string& jugador() const { return jugador_; }
    const Equipo& equipo() const;          // lanza si esta en combate
    const Progreso& progreso() const { return progreso_; }
    bool completada() const { return progreso_.etapa >= numeroEtapas(); }
    bool enCombate() const { return enCombate_; }
    const EtapaAventura& etapaActual() const;  // lanza si ya esta completada
    int nivelRecompensa() const;           // nivel con el que llega un Pokemon nuevo
    std::vector<int> evolucionesPendientes() const;

    // ---------------- Combate ----------------
    // Arma la batalla contra el lider actual. Los datos del rival los manda
    // la interfaz (elegidos de la PokeAPI); el nivel lo decide la aventura.
    std::unique_ptr<Batalla> iniciarCombate(const std::vector<DatosPokemon>& rival,
                                            std::optional<std::uint32_t> semilla = std::nullopt);
    ResultadoCombate terminarCombate(Batalla& batalla);

    // ---------------- Entre combates ----------------
    void evolucionar(int indice, const DatosPokemon& nuevaEspecie);
    void cambiarMovimientos(int indice, const std::vector<DatosMovimiento>& movimientos);
    void aceptarRecompensa(const DatosPokemon& datos);
    void rechazarRecompensa();
    void ponerPrimero(int indice);

private:
    void exigirFueraDeCombate() const;
    std::vector<Entrenamiento> entrenarRezagados();
    Pokemon& miembro(int indice);

    std::string jugador_;
    Equipo equipo_;
    Progreso progreso_;
    bool enCombate_ = false;
};

} // namespace poke
