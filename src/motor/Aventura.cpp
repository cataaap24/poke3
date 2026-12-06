#include "Aventura.h"
#include "Excepciones.h"
#include "Experiencia.h"

#include <algorithm>

namespace poke {

// Los lideres son personajes originales de este juego.
const std::vector<EtapaAventura>& Aventura::etapas() {
    static const std::vector<EtapaAventura> lista = {
        {"Selene", "Líder de tipo Roca", Tipo::Roca, 7, 2, Dificultad::Facil},
        {"Marino", "Líder de tipo Agua", Tipo::Agua, 12, 2, Dificultad::Facil},
        {"Teo", "Líder de tipo Eléctrico", Tipo::Electrico, 17, 3, Dificultad::Normal},
        {"Flora", "Líder de tipo Planta", Tipo::Planta, 22, 3, Dificultad::Normal},
        {"Kira", "Líder de tipo Veneno", Tipo::Veneno, 28, 4, Dificultad::Normal},
        {"Luna", "Líder de tipo Psíquico", Tipo::Psiquico, 34, 4, Dificultad::Normal},
        {"Ígor", "Líder de tipo Fuego", Tipo::Fuego, 40, 5, Dificultad::Dificil},
        {"Dana", "Campeona de tipo Dragón", Tipo::Dragon, 46, 6, Dificultad::Dificil},
    };
    return lista;
}

Aventura::Aventura(std::string jugador, Equipo equipo) : Aventura(std::move(jugador), std::move(equipo), Progreso{}) {}

// Constructor delegado: el de arriba reutiliza este, asi la validacion
// vive en un solo lugar.
Aventura::Aventura(std::string jugador, Equipo equipo, Progreso progreso)
    : jugador_(std::move(jugador)), equipo_(std::move(equipo)), progreso_(progreso) {
    if (jugador_.empty() || jugador_.size() > 20) throw ErrorDatosInvalidos("El nombre debe tener entre 1 y 20 caracteres");
    if (equipo_.vacio()) throw ErrorDatosInvalidos("La aventura necesita al menos un Pokémon");
    if (progreso_.etapa < 0 || progreso_.etapa > numeroEtapas()) throw ErrorDatosInvalidos("Etapa inválida");
    if (progreso_.victorias < 0 || progreso_.derrotas < 0) throw ErrorDatosInvalidos("Progreso inválido");
    equipo_.restaurarTodos();
}

void Aventura::exigirFueraDeCombate() const {
    if (enCombate_) throw ErrorEstadoBatalla("Tu equipo está en pleno combate");
}

const Equipo& Aventura::equipo() const {
    exigirFueraDeCombate();
    return equipo_;
}

Pokemon& Aventura::miembro(int indice) {
    exigirFueraDeCombate();
    return equipo_.en(indice);
}

const EtapaAventura& Aventura::etapaActual() const {
    if (completada()) throw ErrorEstadoBatalla("Ya venciste a todos los líderes");
    return etapas()[progreso_.etapa];
}

int Aventura::nivelRecompensa() const {
    // Llega un poco por debajo del promedio del equipo, para que entrenarlo
    // tenga sentido pero no sea una carga.
    int suma = 0;
    for (int i = 0; i < equipo_.tamano(); ++i) suma += equipo_.en(i).nivel();
    const int promedio = equipo_.vacio() ? NIVEL_INICIAL : suma / equipo_.tamano();
    return std::max(NIVEL_INICIAL, promedio - 2);
}

std::vector<int> Aventura::evolucionesPendientes() const {
    std::vector<int> lista;
    if (enCombate_) return lista;
    for (int i = 0; i < equipo_.tamano(); ++i) {
        if (equipo_.en(i).puedeEvolucionar()) lista.push_back(i);
    }
    return lista;
}

// ---------------------------------------------------------------------------
// Combate
// ---------------------------------------------------------------------------
std::unique_ptr<Batalla> Aventura::iniciarCombate(const std::vector<DatosPokemon>& rival,
                                                  std::optional<std::uint32_t> semilla) {
    exigirFueraDeCombate();
    const EtapaAventura& etapa = etapaActual();
    if (progreso_.recompensaPendiente) throw ErrorEstadoBatalla("Primero decide si sumas un Pokémon a tu equipo");
    if (rival.empty() || static_cast<int>(rival.size()) > Equipo::MAX_POKEMON) {
        throw ErrorDatosInvalidos("El equipo del líder debe tener entre 1 y 6 Pokémon");
    }

    Equipo equipoRival;
    for (const auto& d : rival) equipoRival.agregar(std::make_unique<Pokemon>(d, etapa.nivel));

    equipo_.restaurarTodos();
    auto jugador = std::make_unique<EntrenadorHumano>(jugador_, std::move(equipo_), Mochila::inicial());
    auto lider = std::make_unique<EntrenadorCPU>(etapa.lider, std::move(equipoRival), Mochila::inicial(),
                                                 EstrategiaIA::crear(etapa.dificultad));
    OpcionesBatalla opciones;
    opciones.ladoConExperiencia = 0;
    opciones.multiplicadorExperiencia = MULTIPLICADOR_EXP;

    auto batalla = std::make_unique<Batalla>(std::move(jugador), std::move(lider), Modo::ContraCPU, semilla, opciones);
    enCombate_ = true; // desde aqui equipo_ esta vacio: los Pokemon los tiene la batalla
    return batalla;
}

ResultadoCombate Aventura::terminarCombate(Batalla& batalla) {
    if (!enCombate_) throw ErrorEstadoBatalla("No hay ningún combate en curso");
    if (batalla.fase() != Fase::Terminada) throw ErrorEstadoBatalla("El combate todavía no termina");

    std::unique_ptr<Entrenador> yo = batalla.devolverEntrenador(0);
    equipo_ = std::move(yo->equipo()); // los Pokemon vuelven a la aventura con su experiencia
    enCombate_ = false;
    equipo_.restaurarTodos();

    ResultadoCombate r;
    r.victoria = batalla.ganador() == 0;
    if (r.victoria) {
        ++progreso_.victorias;
        ++progreso_.etapa;
        progreso_.recompensaPendiente = !completada() && equipo_.tamano() < Equipo::MAX_POKEMON;
    } else {
        ++progreso_.derrotas;
    }
    r.entrenamientos = entrenarRezagados();
    r.aventuraCompletada = completada();
    r.recompensaDisponible = progreso_.recompensaPendiente;
    r.evolucionesPendientes = evolucionesPendientes();
    return r;
}

// Sin esto, un equipo que pierde sin debilitar a nadie no gana experiencia
// y queda atascado para siempre frente al mismo lider.
std::vector<Entrenamiento> Aventura::entrenarRezagados() {
    std::vector<Entrenamiento> lista;
    if (completada()) return lista;
    const int objetivo = etapaActual().nivel - MARGEN_ENTRENAMIENTO;
    for (int i = 0; i < equipo_.tamano(); ++i) {
        Pokemon& p = equipo_.en(i);
        const int distancia = objetivo - p.nivel();
        if (distancia <= 0) continue;
        const int meta = p.nivel() + (distancia + 1) / 2; // mitad, redondeando hacia arriba
        const int exp = Experiencia::paraNivel(meta) - p.experiencia();
        const int antes = p.nivel();
        p.ganarExperiencia(exp);
        lista.push_back({i, exp, antes, p.nivel()});
    }
    return lista;
}

// ---------------------------------------------------------------------------
// Entre combates
// ---------------------------------------------------------------------------
void Aventura::evolucionar(int indice, const DatosPokemon& nuevaEspecie) {
    miembro(indice).evolucionar(nuevaEspecie); // Pokemon valida si corresponde
    equipo_.en(indice).restaurar();
}

void Aventura::cambiarMovimientos(int indice, const std::vector<DatosMovimiento>& movimientos) {
    miembro(indice).cambiarMovimientos(movimientos);
}

void Aventura::aceptarRecompensa(const DatosPokemon& datos) {
    exigirFueraDeCombate();
    if (!progreso_.recompensaPendiente) throw ErrorAccionInvalida("No hay ninguna recompensa pendiente");
    equipo_.agregar(std::make_unique<Pokemon>(datos, nivelRecompensa()));
    progreso_.recompensaPendiente = false;
}

void Aventura::rechazarRecompensa() {
    exigirFueraDeCombate();
    progreso_.recompensaPendiente = false;
}

void Aventura::ponerPrimero(int indice) {
    exigirFueraDeCombate();
    equipo_.ponerPrimero(indice);
}

} // namespace poke
