// ---------------------------------------------------------------------------
// Pruebas del motor. Sin bibliotecas externas: cada COMPROBAR cuenta un
// acierto o un fallo, y al final el programa devuelve 1 si algo fallo
// (asi CTest o CLion lo marcan en rojo).
// ---------------------------------------------------------------------------
#include "Aventura.h"
#include "Experiencia.h"
#include "CalculadoraDanio.h"
#include "Excepciones.h"

#include <cmath>
#include <cstdlib>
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
    static int siguienteId = 1; // cada movimiento con id distinto (no se permiten repetidos)
    DatosMovimiento m;
    m.id = siguienteId++;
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


void pruebaExperiencia() {
    std::cout << "Experiencia y niveles...\n";
    COMPROBAR(Experiencia::paraNivel(10) == 1000);
    COMPROBAR(Experiencia::paraNivel(1) == 0);
    // Derrotar a alguien de mas nivel da mas experiencia
    COMPROBAR(Experiencia::porDerrota(100, 20, 10) > Experiencia::porDerrota(100, 20, 30));

    DatosPokemon d = charizard();
    d.nivelEvolucion = 0;
    Pokemon c(d, 10);
    COMPROBAR(c.nivel() == 10 && c.experiencia() == 1000);
    const int vidaMaxAntes = c.vidaMaxima();
    c.recibirDanio(5);
    auto niveles = c.ganarExperiencia(Experiencia::paraNivel(13) - 1000); // justo al 13
    COMPROBAR(niveles.size() == 3 && niveles.back() == 13 && c.nivel() == 13);
    COMPROBAR(c.vidaMaxima() > vidaMaxAntes);
    COMPROBAR(c.vida() == c.vidaMaxima() - 5); // los PS nuevos tambien se suman a la vida actual
    COMPROBAR(c.progresoNivel() == 0.0);
    // Experiencia que no corresponde al nivel
    COMPROBAR(lanza<ErrorDatosInvalidos>([&] { Pokemon p(charizard(), 10, 5000); }));
    COMPROBAR(lanza<ErrorDatosInvalidos>([&] { Pokemon p(charizard(), 10, 999); }));
}

DatosPokemon charmander() {
    DatosPokemon d;
    d.id = 4; d.nombre = "Charmander"; d.tipos = {Tipo::Fuego};
    d.base = {39, 52, 43, 60, 50, 65};
    d.expBase = 62; d.nivelEvolucion = 16; d.idEvolucion = 5;
    d.movimientos = {mov("Ascuas", Tipo::Fuego, Categoria::Especial, 40), mov("Arañazo", Tipo::Normal, Categoria::Fisico, 40)};
    return d;
}

DatosPokemon charmeleon() {
    DatosPokemon d;
    d.id = 5; d.nombre = "Charmeleon"; d.tipos = {Tipo::Fuego};
    d.base = {58, 64, 58, 80, 65, 80};
    d.expBase = 142; d.nivelEvolucion = 36; d.idEvolucion = 6;
    d.movimientos = {mov("Lanzallamas", Tipo::Fuego, Categoria::Especial, 90)};
    return d;
}

void pruebaEvolucion() {
    std::cout << "Evolucion...\n";
    Pokemon p(charmander(), 15);
    COMPROBAR(!p.puedeEvolucionar());
    COMPROBAR(lanza<ErrorAccionInvalida>([&] { p.evolucionar(charmeleon()); }));
    p.ganarExperiencia(Experiencia::paraNivel(16) - p.experiencia());
    COMPROBAR(p.puedeEvolucionar());
    COMPROBAR(lanza<ErrorAccionInvalida>([&] { p.evolucionar(charizard()); })); // especie equivocada
    const int nivel = p.nivel(), exp = p.experiencia();
    const std::string primerMov = p.movimientos()[0].nombre();
    p.evolucionar(charmeleon());
    COMPROBAR(p.nombre() == "Charmeleon" && p.id() == 5);
    COMPROBAR(p.nivel() == nivel && p.experiencia() == exp);
    COMPROBAR(p.movimientos()[0].nombre() == primerMov); // conserva sus movimientos
    COMPROBAR(p.idEvolucion() == 6 && !p.puedeEvolucionar());

    // Cambiar movimientos: si alguno es invalido, no cambia nada
    auto antes = p.movimientos().size();
    std::vector<DatosMovimiento> malos = {mov("Lanzallamas", Tipo::Fuego, Categoria::Especial, 90),
                                          mov("Roto", Tipo::Fuego, Categoria::Especial, 0)};
    COMPROBAR(lanza<ErrorDatosInvalidos>([&] { p.cambiarMovimientos(malos); }));
    COMPROBAR(p.movimientos().size() == antes);
    auto repetido = mov("Lanzallamas", Tipo::Fuego, Categoria::Especial, 90);
    COMPROBAR(lanza<ErrorDatosInvalidos>([&] { p.cambiarMovimientos({repetido, repetido}); }));
    p.cambiarMovimientos({mov("Lanzallamas", Tipo::Fuego, Categoria::Especial, 90),
                          mov("Garra Dragón", Tipo::Dragon, Categoria::Fisico, 80)});
    COMPROBAR(p.movimientos().size() == 2);
    // datos() reconstruye todo lo necesario para guardar
    Pokemon copia(p.datos(), p.nivel(), p.experiencia());
    COMPROBAR(copia.nombre() == p.nombre() && copia.vidaMaxima() == p.vidaMaxima() && copia.movimientos().size() == 2);
}

void pruebaEquipo() {
    std::cout << "Equipo...\n";
    Equipo eq = equipoDe({charizard(), blastoise(), venusaur()});
    eq.ponerPrimero(2);
    COMPROBAR(eq.en(0).nombre() == "Venusaur" && eq.en(1).nombre() == "Charizard" && eq.en(2).nombre() == "Blastoise");
    eq.en(0).recibirDanio(1000);
    eq.restaurarTodos();
    COMPROBAR(eq.en(0).vida() == eq.en(0).vidaMaxima() && eq.indiceActivo() == 0);
}

// Juega el combate actual de la aventura con un jugador tipo "Normal".
Fase jugarCombate(Batalla& b, Aleatorio& azar) {
    auto ref = EstrategiaIA::crear(Dificultad::Normal);
    int guardia = 0;
    while (b.fase() != Fase::Terminada && ++guardia < 500) {
        if (b.necesitaReemplazo(0)) { b.registrarReemplazo(0, ref->elegirReemplazo(b, 0, azar)); continue; }
        try { b.registrarAccion(0, ref->decidir(b, 0, azar)); }
        catch (const ErrorJuego&) { b.registrarAccion(0, std::make_unique<AccionAtacar>(0)); }
    }
    return b.fase();
}

void pruebaAventura() {
    std::cout << "Aventura...\n";
    Equipo inicial;
    inicial.agregar(std::make_unique<Pokemon>(charmander(), Aventura::NIVEL_INICIAL));
    Aventura av("Cata", std::move(inicial));
    COMPROBAR(av.etapaActual().lider == "Selene" && av.etapaActual().nivel == 7);
    COMPROBAR(av.equipo().tamano() == 1);

    // Rival debil: dos Pokemon del nivel del primer lider
    DatosPokemon debil = venusaur();
    debil.base = {30, 30, 30, 30, 30, 30};
    debil.expBase = 60;
    auto batalla = av.iniciarCombate({debil, debil}, 11);
    COMPROBAR(av.enCombate());
    COMPROBAR(lanza<ErrorEstadoBatalla>([&] { av.equipo(); }));             // el equipo esta prestado
    COMPROBAR(lanza<ErrorEstadoBatalla>([&] { av.iniciarCombate({debil}); })); // no dos a la vez
    COMPROBAR(batalla->entrenador(1).equipo().en(0).nivel() == 7);          // el nivel lo decide la aventura

    Aleatorio azar(5);
    jugarCombate(*batalla, azar);
    bool huboExp = false;
    for (const auto& e : batalla->historial()) if (e.tipo == TipoEvento::Experiencia && e.lado == 0) huboExp = true;
    COMPROBAR(huboExp);
    ResultadoCombate r = av.terminarCombate(*batalla);
    COMPROBAR(!av.enCombate());
    COMPROBAR(lanza<ErrorEstadoBatalla>([&] { batalla->entrenador(0); }));  // ya lo devolvio
    COMPROBAR(av.equipo().en(0).experiencia() > Experiencia::paraNivel(Aventura::NIVEL_INICIAL));
    COMPROBAR(av.equipo().en(0).vida() == av.equipo().en(0).vidaMaxima()); // se curo
    if (r.victoria) {
        COMPROBAR(av.progreso().etapa == 1 && r.recompensaDisponible);
        COMPROBAR(lanza<ErrorEstadoBatalla>([&] { av.iniciarCombate({debil}); })); // falta decidir la recompensa
        av.aceptarRecompensa(blastoise());
        COMPROBAR(av.equipo().tamano() == 2 && !av.progreso().recompensaPendiente);
        COMPROBAR(lanza<ErrorAccionInvalida>([&] { av.aceptarRecompensa(blastoise()); }));
        av.ponerPrimero(1);
        COMPROBAR(av.equipo().en(0).nombre() == "Blastoise");
    } else {
        COMPROBAR(av.progreso().etapa == 0 && av.progreso().derrotas == 1);
    }
}

// Aventura completa con datos realistas: comprueba que el ritmo de
// experiencia permite llegar al final y que el motor no se traba.
void pruebaAventuraCompleta() {
    std::cout << "Aventura completa (simulada)...\n";
    int completadas = 0, derrotasTotales = 0, avanzaron = 0;
    for (std::uint32_t semilla = 1; semilla <= 12; ++semilla) {
        Equipo inicial;
        inicial.agregar(std::make_unique<Pokemon>(charmander(), Aventura::NIVEL_INICIAL));
        Aventura av("Cata", std::move(inicial));
        Aleatorio azar(semilla);
        int combates = 0;
        while (!av.completada() && combates < 60) {
            const auto& etapa = av.etapaActual();
            // Rivales: especies de fuerza creciente segun la etapa
            std::vector<DatosPokemon> rival;
            for (int i = 0; i < etapa.tamanoEquipo; ++i) {
                // Tipo neutro: la simulacion mide el ritmo de niveles, no los tipos
                DatosPokemon d = venusaur();
                d.tipos = {Tipo::Normal};
                const int b = std::min(100, 50 + av.progreso().etapa * 7);
                d.base = {b, b, b, b, b, b};
                d.expBase = 60 + av.progreso().etapa * 25;
                const int poder = std::min(110, 35 + etapa.nivel * 2);
                d.movimientos = {mov("Golpe", Tipo::Normal, Categoria::Fisico, poder),
                                 mov("Rayo", Tipo::Normal, Categoria::Especial, poder - 10)};
                rival.push_back(d);
            }
            auto batalla = av.iniciarCombate(rival, semilla * 100 + combates);
            jugarCombate(*batalla, azar);
            ResultadoCombate r = av.terminarCombate(*batalla);
            ++combates;
            if (!r.victoria) ++derrotasTotales;
            if (semilla == 1 && std::getenv("DEPURAR")) {
                std::cout << "    etapa " << av.progreso().etapa << (r.victoria ? " gano" : " perdio") << " niveles:";
                for (int i = 0; i < av.equipo().tamano(); ++i) std::cout << " " << av.equipo().en(i).nivel();
                std::cout << "\n";
            }
            for (int i : r.evolucionesPendientes) {
                if (av.equipo().en(i).idEvolucion() == 5) av.evolucionar(i, charmeleon());
                else if (av.equipo().en(i).idEvolucion() == 6) { DatosPokemon z = charizard(); z.expBase = 240; av.evolucionar(i, z); }
            }
            // Como hace la interfaz: al subir de nivel aprenden movimientos mas fuertes
            for (int i = 0; i < av.equipo().tamano(); ++i) {
                const Pokemon& p = av.equipo().en(i);
                const int poder = std::min(110, 35 + p.nivel() * 2);
                av.cambiarMovimientos(i, {mov("Propio", p.tipos()[0], Categoria::Especial, poder),
                                          mov("Cobertura", Tipo::Normal, Categoria::Fisico, poder - 15)});
            }
            if (r.recompensaDisponible) {
                DatosPokemon nuevo = av.equipo().tamano() % 2 ? blastoise() : venusaur();
                nuevo.movimientos = {mov("Golpe", Tipo::Normal, Categoria::Fisico, 80), mov("Tajo", Tipo::Lucha, Categoria::Fisico, 75)};
                av.aceptarRecompensa(nuevo);
            }
        }
        if (av.completada()) ++completadas;
        if (av.progreso().etapa >= 5) ++avanzaron;
        // Nadie queda muy por debajo del lider al que se enfrenta
        if (!av.completada()) {
            for (int i = 0; i < av.equipo().tamano(); ++i) {
                COMPROBAR(av.equipo().en(i).nivel() >= av.etapaActual().nivel - Aventura::MARGEN_ENTRENAMIENTO - 2);
            }
        }
        if (semilla == 1) {
            std::cout << "  ejemplo: " << combates << " combates, niveles finales:";
            for (int i = 0; i < av.equipo().tamano(); ++i) std::cout << " " << av.equipo().en(i).nombre() << " " << av.equipo().en(i).nivel();
            std::cout << "\n";
        }
    }
    std::cout << "  " << completadas << " de 12 completadas, " << avanzaron << " pasaron del quinto lider, "
              << derrotasTotales << " derrotas en total\n";
    COMPROBAR(avanzaron >= 9);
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
    pruebaExperiencia();
    pruebaEvolucion();
    pruebaEquipo();
    pruebaAventura();
    pruebaAventuraCompleta();
    std::cout << "\n" << aciertos << " comprobaciones correctas, " << fallos << " fallidas\n";
    return fallos == 0 ? 0 : 1;
}
