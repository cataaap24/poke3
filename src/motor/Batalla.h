#pragma once
// ---------------------------------------------------------------------------
// Batalla por turnos entre dos entrenadores.
//
// Ciclo de un turno:
//   1. Fase EsperandoAcciones: cada humano envia su accion con
//      registrarAccion(). La CPU decide sola. Cuando estan las dos, se
//      resuelve el turno (ordenar, ejecutar, efectos de fin de turno).
//   2. Si un Pokemon se debilito y a su entrenador le quedan otros, la
//      batalla pasa a EsperandoReemplazo hasta que escoja cual entra.
//   3. Si a alguien no le quedan Pokemon, pasa a Terminada.
//
// Cada llamada devuelve los eventos que produjo, para que la interfaz los
// muestre en orden.
// ---------------------------------------------------------------------------
#include "Entrenador.h"
#include "Evento.h"
#include "Aleatorio.h"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace poke {

enum class Fase { EsperandoAcciones, EsperandoReemplazo, Terminada };

// Opciones que cambian las reglas de una batalla.
struct OpcionesBatalla {
    // Lado que gana experiencia al debilitar rivales (-1 = ninguno).
    // En la aventura es el jugador (lado 0); en combate rapido nadie.
    int ladoConExperiencia = -1;
    double multiplicadorExperiencia = 1.0;
};
enum class Modo { ContraCPU, DosJugadores };

std::string claveDeFase(Fase f);
std::string claveDeModo(Modo m);

class Batalla {
public:
    static constexpr int EMPATE = 2;
    static constexpr int SIN_GANADOR = -1;

    // semilla: opcional. Con semilla fija la batalla es reproducible (pruebas).
    Batalla(std::unique_ptr<Entrenador> jugador1, std::unique_ptr<Entrenador> jugador2, Modo modo,
            std::optional<std::uint32_t> semilla = std::nullopt, OpcionesBatalla opciones = {});

    // No se copia: es duena de los entrenadores y de su historial.
    Batalla(const Batalla&) = delete;
    Batalla& operator=(const Batalla&) = delete;

    // ---------------- Consultas (const) ----------------
    const Entrenador& entrenador(int lado) const;
    static int rival(int lado) { return 1 - lado; }
    Modo modo() const { return modo_; }
    Fase fase() const { return fase_; }
    int turno() const { return turno_; }
    int ganador() const { return ganador_; } // 0, 1, EMPATE o SIN_GANADOR
    bool necesitaAccion(int lado) const;
    bool necesitaReemplazo(int lado) const;
    const std::vector<Evento>& historial() const { return historial_; }

    // ---------------- Comandos ----------------
    // Lanzan ErrorAccionInvalida o ErrorEstadoBatalla si no se puede.
    std::vector<Evento> registrarAccion(int lado, std::unique_ptr<Accion> accion);
    std::vector<Evento> registrarReemplazo(int lado, int indicePokemon);
    std::vector<Evento> rendirse(int lado);

    // Cuando la batalla termina, entrega el entrenador (con su equipo) a
    // quien lo pida: asi la aventura recupera a sus Pokemon con la
    // experiencia ganada. Despues de esto ese lado ya no se puede consultar.
    // Es transferencia de propiedad con unique_ptr y std::move.
    std::unique_ptr<Entrenador> devolverEntrenador(int lado);

private:
    // Las acciones son las unicas clases de afuera que pueden modificar la
    // batalla por dentro (emitir eventos, aplicar dano, cambiar Pokemon).
    // friend da ese acceso solo a ellas, sin volver publicos estos metodos
    // para todo el programa (por ejemplo para la IA, que solo debe leer).
    friend class AccionAtacar;
    friend class AccionCambiar;
    friend class AccionUsarObjeto;

    Entrenador& entrenadorMut(int lado);
    void validarLado(int lado) const;
    void emitir(Evento e);
    // Aplica dano al Pokemon activo de 'lado' y emite Danio (y Debilitado si cae).
    int infligirDanio(int lado, int cantidad, const std::string& texto,
                      double efectividad = 1.0, bool critico = false);
    void entrarPokemon(int lado, int indice);
    void repartirExperiencia(int ladoGanador, const Pokemon& derrotado);

    void resolverTurno();
    void efectosFinDeTurno();
    bool verificarFin();
    void prepararSiguienteFase();
    void resolverReemplazosAutomaticos();
    void pedirAccionesCPU();
    std::vector<Evento> eventosDesde(size_t inicio) const;

    std::array<std::unique_ptr<Entrenador>, 2> entrenadores_;
    std::array<std::unique_ptr<Accion>, 2> pendientes_;
    std::array<bool, 2> reemplazoPendiente_{{false, false}};
    Modo modo_;
    OpcionesBatalla opciones_;
    Fase fase_ = Fase::EsperandoAcciones;
    int turno_ = 0;
    int ganador_ = SIN_GANADOR;
    Aleatorio azar_;
    std::vector<Evento> historial_;
};

} // namespace poke
