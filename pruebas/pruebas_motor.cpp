// ---------------------------------------------------------------------------
// Pruebas del motor. Sin bibliotecas externas: cada COMPROBAR cuenta un
// acierto o un fallo, y al final el programa devuelve 1 si algo fallo
// (asi CTest o CLion lo marcan en rojo).
// ---------------------------------------------------------------------------
#include "Batalla.h"
#include "CalculadoraDanio.h"
#include "Excepciones.h"

#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>

using namespace poke;

static int aciertos = 0, fallos = 0;

#define COMPROBAR(cond)                                                                   \
    do {                                                                                  \
        if (cond) { ++aciertos; }                                                         \
        else { ++fallos; std::cerr << "  FALLO linea " << __LINE__ << ": " #cond "\n"; } \
    } while (0)

template <typename Excepcion>
bool lanza(const std::function<void()>& f) {
    try { f(); } catch (const Excepcion&) { return true; } catch (...) { return false; }
    return false;
}

// ---------------------------------------------------------------------------
// Datos de ejemplo (valores reales de la PokeAPI)
// ---------------------------------------------------------------------------
DatosMovimiento mov(const std::string& nombre, Tipo tipo, Categoria cat, int poder, int precision = 100,
                    int pp = 15) {
    DatosMovimiento m;
    m.id = 1;
    m.nombre = nombre;
    m.tipo = tipo;
    m.categoria = cat;
    m.poder = poder;
    m.precision = precision;
    m.pp = pp;
    return m;
}

DatosPokemon charizard() {
    DatosPokemon d;
    d.id = 6; d.nombre = "Charizard"; d.tipos = {Tipo::Fuego, Tipo::Volador};
    d.base = {78, 84, 78, 109, 85, 100};
    d.movimientos = {mov("Lanzallamas", Tipo::Fuego, Categoria::Especial, 90),
                     mov("Ataque Ala", Tipo::Volador, Categoria::Fisico, 60)};
    return d;
}

DatosPokemon blastoise() {
    DatosPokemon d;
    d.id = 9; d.nombre = "Blastoise"; d.tipos = {Tipo::Agua};
    d.base = {79, 83, 100, 85, 105, 78};
    d.movimientos = {mov("Hidrobomba", Tipo::Agua, Categoria::Especial, 110, 80, 5),
                     mov("Mordisco", Tipo::Siniestro, Categoria::Fisico, 60)};
    return d;
}

DatosPokemon venusaur() {
    DatosPokemon d;
    d.id = 3; d.nombre = "Venusaur"; d.tipos = {Tipo::Planta, Tipo::Veneno};
    d.base = {80, 82, 83, 100, 100, 80};
    d.movimientos = {mov("Rayo Solar", Tipo::Planta, Categoria::Especial, 120),
                     mov("Bomba Lodo", Tipo::Veneno, Categoria::Especial, 90)};
    return d;
}

Equipo equipoDe(std::initializer_list<DatosPokemon> lista) {
    Equipo e;
    for (const auto& d : lista) e.agregar(std::make_unique<Pokemon>(d));
    return e;
}

// ---------------------------------------------------------------------------
void pruebaTipos() {
    std::cout << "Tipos...\n";
    COMPROBAR(efectividad(Tipo::Fuego, Tipo::Planta) == 2.0);
    COMPROBAR(efectividad(Tipo::Agua, Tipo::Fuego) == 2.0);
    COMPROBAR(efectividad(Tipo::Electrico, Tipo::Tierra) == 0.0);
    COMPROBAR(efectividad(Tipo::Normal, Tipo::Fantasma) == 0.0);
    COMPROBAR(efectividad(Tipo::Dragon, Tipo::Hada) == 0.0);
    COMPROBAR(efectividad(Tipo::Hielo, std::vector<Tipo>{Tipo::Tierra, Tipo::Volador}) == 4.0);
    COMPROBAR(efectividad(Tipo::Agua, std::vector<Tipo>{Tipo::Fuego, Tipo::Volador}) == 2.0);
    COMPROBAR(efectividad(Tipo::Planta, std::vector<Tipo>{Tipo::Fuego, Tipo::Volador}) == 0.25);
    COMPROBAR(tipoDesdeClave("psychic") == Tipo::Psiquico);
    COMPROBAR(lanza<ErrorDatosInvalidos>([] { tipoDesdeClave("cosmico"); }));
}

void pruebaEstadisticas() {
    std::cout << "Estadisticas...\n";
    Pokemon c(charizard());
    // Valores de Charizard a nivel 50 con IV 31 y EV 0 (calculadoras oficiales)
    COMPROBAR(c.vidaMaxima() == 153);
    COMPROBAR(c.stats().ataque == 104);
    COMPROBAR(c.stats().ataqueEsp == 129);
    COMPROBAR(c.stats().velocidad == 120);
}

void pruebaVidaYValidacion() {
    std::cout << "Vida y validaciones...\n";
    Pokemon c(charizard());
    COMPROBAR(c.recibirDanio(500) == 153); // no aplica mas dano del que hay
    COMPROBAR(c.vida() == 0 && c.debilitado());
    COMPROBAR(c.curar(50) == 0);           // una pocion no cura a un debilitado
    c.revivir(50);
    COMPROBAR(c.vida() == 76);
    COMPROBAR(c.curar(1000) == 77 && c.vida() == c.vidaMaxima()); // tope en la vida maxima

    DatosPokemon malo = charizard();
    malo.base.ataque = 0;
    COMPROBAR(lanza<ErrorDatosInvalidos>([&] { Pokemon p(malo); }));
    malo = charizard();
    malo.movimientos.clear();
    COMPROBAR(lanza<ErrorDatosInvalidos>([&] { Pokemon p(malo); }));
    malo = charizard();
    malo.tipos = {Tipo::Fuego, Tipo::Agua, Tipo::Hada};
    COMPROBAR(lanza<ErrorDatosInvalidos>([&] { Pokemon p(malo); }));

    std::ostringstream os;
    os << c; // operador << sobrecargado (friend)
    COMPROBAR(os.str() == "Charizard Nv.50 (Fuego/Volador) PS 153/153");
}

void pruebaDanio() {
    std::cout << "Calculo de dano...\n";
    Pokemon c(charizard()), b(blastoise()), v(venusaur());
    // Lanzallamas contra Venusaur: super eficaz y con STAB
    double contraPlanta = CalculadoraDanio::danioEsperado(c, v, c.movimientos()[0]);
    double contraAgua = CalculadoraDanio::danioEsperado(c, b, c.movimientos()[0]);
    COMPROBAR(contraPlanta > 3.5 * contraAgua); // x2 contra x0.5 = 4 veces
    Aleatorio azar(42);
    for (int i = 0; i < 200; ++i) {
        ResultadoDanio r = CalculadoraDanio::calcular(c, v, c.movimientos()[0], azar);
        COMPROBAR(r.efectividad == 2.0 && r.stab);
        COMPROBAR(r.danio >= 1 && r.danio < v.vidaMaxima() * 2);
    }
    // Quemadura reduce a la mitad el dano fisico (polimorfismo del estado)
    double fisicoAntes = CalculadoraDanio::danioEsperado(c, b, c.movimientos()[1]);
    COMPROBAR(c.aplicarEstado(TipoEstado::Paralisis, azar));
    COMPROBAR(!c.aplicarEstado(TipoEstado::Quemadura, azar)); // ya tiene un estado
    c.curarEstado();
    Pokemon c2(charizard());
    COMPROBAR(!c2.aplicarEstado(TipoEstado::Quemadura, azar)); // Fuego es inmune a quemarse
    Pokemon b2(blastoise());
    COMPROBAR(b2.aplicarEstado(TipoEstado::Quemadura, azar));
    Pokemon c3(charizard());
    double fisicoBlastoise = CalculadoraDanio::danioEsperado(b, c3, b.movimientos()[1]);
    double fisicoQuemado = CalculadoraDanio::danioEsperado(b2, c3, b2.movimientos()[1]);
    COMPROBAR(std::abs(fisicoQuemado - fisicoBlastoise * 0.5) < 0.01);
    COMPROBAR(fisicoAntes > 0);
}

void pruebaMochila() {
    std::cout << "Objetos...\n";
    Mochila m = Mochila::inicial();
    Pokemon c(charizard());
    std::string motivo;
    COMPROBAR(!m.objeto("superpocion").puedeUsarseEn(c, motivo)); // vida completa
    c.recibirDanio(100);
    COMPROBAR(m.objeto("superpocion").puedeUsarseEn(c, motivo));
    m.objeto("superpocion").usar(c);
    COMPROBAR(c.vida() == 113);
    m.consumir("superpocion");
    m.consumir("superpocion");
    COMPROBAR(m.cantidad("superpocion") == 0);
    COMPROBAR(lanza<ErrorAccionInvalida>([&] { m.consumir("superpocion"); }));
    COMPROBAR(lanza<ErrorAccionInvalida>([&] { m.objeto("masterball"); }));
}

std::unique_ptr<Batalla> batallaContraCPU(Dificultad d, std::uint32_t semilla) {
    auto j1 = std::make_unique<EntrenadorHumano>("Cata", equipoDe({charizard(), blastoise(), venusaur()}),
                                                 Mochila::inicial());
    auto j2 = std::make_unique<EntrenadorCPU>("CPU", equipoDe({venusaur(), charizard(), blastoise()}),
                                              Mochila::inicial(), EstrategiaIA::crear(d));
    return std::make_unique<Batalla>(std::move(j1), std::move(j2), Modo::ContraCPU, semilla);
}

void pruebaBatallaContraCPU() {
    std::cout << "Batalla contra la CPU...\n";
    for (Dificultad d : {Dificultad::Facil, Dificultad::Normal, Dificultad::Dificil}) {
        for (std::uint32_t semilla = 1; semilla <= 30; ++semilla) {
            auto b = batallaContraCPU(d, semilla);
            COMPROBAR(b->fase() == Fase::EsperandoAcciones && b->necesitaAccion(0) && !b->necesitaAccion(1));
            int guardia = 0;
            while (b->fase() != Fase::Terminada && ++guardia < 300) {
                if (b->necesitaReemplazo(0)) {
                    const Equipo& eq = b->entrenador(0).equipo();
                    for (int i = 0; i < eq.tamano(); ++i) if (eq.puedeEntrar(i)) { b->registrarReemplazo(0, i); break; }
                    continue;
                }
                // El humano siempre usa el mejor ataque contra el rival actual
                const Pokemon& mio = b->entrenador(0).equipo().activo();
                const Pokemon& rival = b->entrenador(1).equipo().activo();
                int mejor = 0; double mejorD = -1;
                for (size_t i = 0; i < mio.movimientos().size(); ++i) {
                    if (mio.movimientos()[i].agotado()) continue;
                    double dd = CalculadoraDanio::danioEsperado(mio, rival, mio.movimientos()[i]);
                    if (dd > mejorD) { mejorD = dd; mejor = static_cast<int>(i); }
                }
                b->registrarAccion(0, std::make_unique<AccionAtacar>(mejor));
            }
            COMPROBAR(b->fase() == Fase::Terminada);
            COMPROBAR(b->ganador() == 0 || b->ganador() == 1 || b->ganador() == Batalla::EMPATE);
            COMPROBAR(b->historial().back().tipo == TipoEvento::Fin);
            // El perdedor no tiene Pokemon en pie
            if (b->ganador() == 0 || b->ganador() == 1) {
                COMPROBAR(b->entrenador(Batalla::rival(b->ganador())).equipo().todosDebilitados());
            }
        }
    }
}

void pruebaReglasDeBatalla() {
    std::cout << "Reglas de batalla...\n";
    auto b = batallaContraCPU(Dificultad::Normal, 7);
    // Cambiar al que ya esta en combate
    COMPROBAR(lanza<ErrorAccionInvalida>([&] { b->registrarAccion(0, std::make_unique<AccionCambiar>(0)); }));
    // Movimiento que no existe
    COMPROBAR(lanza<ErrorAccionInvalida>([&] { b->registrarAccion(0, std::make_unique<AccionAtacar>(3)); }));
    // Pocion con la vida llena
    COMPROBAR(lanza<ErrorAccionInvalida>([&] {
        b->registrarAccion(0, std::make_unique<AccionUsarObjeto>("superpocion", 0));
    }));
    // La CPU no recibe acciones desde afuera
    COMPROBAR(lanza<ErrorEstadoBatalla>([&] { b->registrarAccion(1, std::make_unique<AccionAtacar>(0)); }));
    // Reemplazo cuando no hace falta
    COMPROBAR(lanza<ErrorEstadoBatalla>([&] { b->registrarReemplazo(0, 1); }));
    // Un cambio valido resuelve el turno y deja a Blastoise en combate
    auto eventos = b->registrarAccion(0, std::make_unique<AccionCambiar>(1));
    COMPROBAR(!eventos.empty() && eventos.front().tipo == TipoEvento::Turno);
    COMPROBAR(b->entrenador(0).equipo().indiceActivo() == 1 || b->fase() == Fase::EsperandoReemplazo);
    // Rendirse termina la batalla
    b->rendirse(0);
    COMPROBAR(b->fase() == Fase::Terminada && b->ganador() == 1);
    COMPROBAR(lanza<ErrorEstadoBatalla>([&] { b->registrarAccion(0, std::make_unique<AccionAtacar>(0)); }));
}

void pruebaDosJugadores() {
    std::cout << "Dos jugadores...\n";
    auto j1 = std::make_unique<EntrenadorHumano>("Ana", equipoDe({charizard()}), Mochila::inicial());
    auto j2 = std::make_unique<EntrenadorHumano>("Beto", equipoDe({venusaur()}), Mochila::inicial());
    Batalla b(std::move(j1), std::move(j2), Modo::DosJugadores, 3);
    // El primero en escoger no resuelve nada: falta el otro
    auto ev = b.registrarAccion(0, std::make_unique<AccionAtacar>(0));
    COMPROBAR(ev.empty() && b.turno() == 0 && !b.necesitaAccion(0) && b.necesitaAccion(1));
    COMPROBAR(lanza<ErrorEstadoBatalla>([&] { b.registrarAccion(0, std::make_unique<AccionAtacar>(1)); }));
    ev = b.registrarAccion(1, std::make_unique<AccionAtacar>(0));
    COMPROBAR(b.turno() == 1 && !ev.empty());
    // Charizard es mas rapido (120 contra 100): ataca primero
    int primerAtaque = -1;
    for (const auto& e : ev) if (e.tipo == TipoEvento::Ataque) { primerAtaque = e.lado; break; }
    COMPROBAR(primerAtaque == 0);
}

void pruebaForcejeo() {
    std::cout << "Forcejeo...\n";
    DatosPokemon d = charizard();
    d.movimientos = {mov("Ascuas", Tipo::Fuego, Categoria::Especial, 40, 100, 1)};
    auto j1 = std::make_unique<EntrenadorHumano>("Ana", equipoDe({d}), Mochila::inicial());
    auto j2 = std::make_unique<EntrenadorHumano>("Beto", equipoDe({blastoise()}), Mochila::inicial());
    Batalla b(std::move(j1), std::move(j2), Modo::DosJugadores, 5);
    b.registrarAccion(0, std::make_unique<AccionAtacar>(0));
    b.registrarAccion(1, std::make_unique<AccionAtacar>(1));
    COMPROBAR(b.entrenador(0).equipo().activo().sinPP());
    if (b.fase() == Fase::EsperandoAcciones) {
        int vidaAntes = b.entrenador(0).equipo().activo().vida();
        auto ev = b.registrarAccion(0, std::make_unique<AccionAtacar>(0)); // se convierte en Forcejeo
        b.registrarAccion(1, std::make_unique<AccionAtacar>(1));
        bool huboForcejeo = false;
        for (const auto& e : b.historial()) if (e.tipo == TipoEvento::Ataque && e.detalle == "Forcejeo") huboForcejeo = true;
        COMPROBAR(huboForcejeo);
        COMPROBAR(b.entrenador(0).equipo().activo().vida() < vidaAntes); // retroceso y golpe rival
    }
}

int main() {
    pruebaTipos();
    pruebaEstadisticas();
    pruebaVidaYValidacion();
    pruebaDanio();
    pruebaMochila();
    pruebaBatallaContraCPU();
    pruebaReglasDeBatalla();
    pruebaDosJugadores();
    pruebaForcejeo();
    std::cout << "\n" << aciertos << " comprobaciones correctas, " << fallos << " fallidas\n";
    return fallos == 0 ? 0 : 1;
}
