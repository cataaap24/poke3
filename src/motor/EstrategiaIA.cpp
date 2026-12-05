#include "EstrategiaIA.h"
#include "Batalla.h"
#include "CalculadoraDanio.h"
#include "Excepciones.h"

#include <algorithm>
#include <vector>

namespace poke {

Dificultad dificultadDesdeClave(const std::string& clave) {
    if (clave == "facil") return Dificultad::Facil;
    if (clave == "normal") return Dificultad::Normal;
    if (clave == "dificil") return Dificultad::Dificil;
    throw ErrorDatosInvalidos("Dificultad desconocida: '" + clave + "'");
}

std::string claveDeDificultad(Dificultad d) {
    switch (d) {
        case Dificultad::Facil:   return "facil";
        case Dificultad::Normal:  return "normal";
        case Dificultad::Dificil: return "dificil";
    }
    return "normal";
}

std::unique_ptr<EstrategiaIA> EstrategiaIA::crear(Dificultad d) {
    switch (d) {
        case Dificultad::Facil:   return std::make_unique<IAFacil>();
        case Dificultad::Normal:  return std::make_unique<IANormal>();
        case Dificultad::Dificil: return std::make_unique<IADificil>();
    }
    return std::make_unique<IANormal>();
}

// ---------------------------------------------------------------------------
// Utilidades compartidas
// ---------------------------------------------------------------------------
int EstrategiaIA::mejorMovimiento(const Pokemon& atk, const Pokemon& def, double* danioOut) {
    int mejor = -1;
    double mejorDanio = -1.0;
    const auto& movs = atk.movimientos();
    for (size_t i = 0; i < movs.size(); ++i) {
        if (movs[i].agotado()) continue;
        const double d = CalculadoraDanio::danioEsperado(atk, def, movs[i]);
        if (d > mejorDanio) { mejorDanio = d; mejor = static_cast<int>(i); }
    }
    if (danioOut) *danioOut = std::max(0.0, mejorDanio);
    return mejor; // -1 si no quedan PP (la batalla usara Forcejeo)
}

int EstrategiaIA::movimientoAlAzar(const Pokemon& atk, Aleatorio& azar) {
    std::vector<int> disponibles;
    for (size_t i = 0; i < atk.movimientos().size(); ++i) {
        if (!atk.movimientos()[i].agotado()) disponibles.push_back(static_cast<int>(i));
    }
    if (disponibles.empty()) return -1;
    return disponibles[azar.entero(0, static_cast<int>(disponibles.size()) - 1)];
}

double EstrategiaIA::amenaza(const Pokemon& atk, const Pokemon& def) {
    double d = 0.0;
    mejorMovimiento(atk, def, &d);
    return d;
}

// Positivo = mi Pokemon le gana el duelo al rival. Compara que fraccion de
// la vida del otro quita cada uno por turno.
double EstrategiaIA::puntajeEnfrentamiento(const Pokemon& mio, const Pokemon& rival) {
    const double ofensiva = amenaza(mio, rival) / std::max(1, rival.vida());
    const double defensiva = amenaza(rival, mio) / std::max(1, mio.vida());
    return ofensiva - defensiva;
}

int EstrategiaIA::elegirReemplazo(const Batalla& b, int lado, Aleatorio&) {
    const Equipo& mio = b.entrenador(lado).equipo();
    const Pokemon& rival = b.entrenador(Batalla::rival(lado)).equipo().activo();
    int mejor = -1;
    double mejorPuntaje = -1e9;
    for (int i = 0; i < mio.tamano(); ++i) {
        if (!mio.puedeEntrar(i)) continue;
        const double p = puntajeEnfrentamiento(mio.en(i), rival);
        if (p > mejorPuntaje) { mejorPuntaje = p; mejor = i; }
    }
    return mejor;
}

// ---------------------------------------------------------------------------
// Facil: ataque al azar
// ---------------------------------------------------------------------------
std::unique_ptr<Accion> IAFacil::decidir(const Batalla& b, int lado, Aleatorio& azar) {
    const Pokemon& mio = b.entrenador(lado).equipo().activo();
    return std::make_unique<AccionAtacar>(movimientoAlAzar(mio, azar));
}

int IAFacil::elegirReemplazo(const Batalla& b, int lado, Aleatorio& azar) {
    const Equipo& eq = b.entrenador(lado).equipo();
    std::vector<int> opciones;
    for (int i = 0; i < eq.tamano(); ++i) if (eq.puedeEntrar(i)) opciones.push_back(i);
    if (opciones.empty()) return -1;
    return opciones[azar.entero(0, static_cast<int>(opciones.size()) - 1)];
}

// ---------------------------------------------------------------------------
// Normal: el ataque mas fuerte casi siempre, y se cura si esta muy debil
// ---------------------------------------------------------------------------
std::unique_ptr<Accion> IANormal::decidir(const Batalla& b, int lado, Aleatorio& azar) {
    const Entrenador& yo = b.entrenador(lado);
    const Equipo& eq = yo.equipo();
    const Pokemon& mio = eq.activo();
    const Pokemon& rival = b.entrenador(Batalla::rival(lado)).equipo().activo();

    if (mio.fraccionVida() < 0.25 && azar.probabilidad(60)) {
        for (const char* clave : {"hiperpocion", "superpocion"}) {
            if (yo.mochila().cantidad(clave) > 0) {
                return std::make_unique<AccionUsarObjeto>(clave, eq.indiceActivo());
            }
        }
    }
    if (azar.probabilidad(75)) return std::make_unique<AccionAtacar>(mejorMovimiento(mio, rival));
    return std::make_unique<AccionAtacar>(movimientoAlAzar(mio, azar));
}

// ---------------------------------------------------------------------------
// Dificil
// ---------------------------------------------------------------------------
std::unique_ptr<Accion> IADificil::decidir(const Batalla& b, int lado, Aleatorio& azar) {
    const Entrenador& yo = b.entrenador(lado);
    const Equipo& eq = yo.equipo();
    const Pokemon& mio = eq.activo();
    const Pokemon& rival = b.entrenador(Batalla::rival(lado)).equipo().activo();
    const auto& movs = mio.movimientos();

    // 1. Si algun movimiento probablemente lo debilita, rematar. Entre los que
    //    rematan se prefiere el de mas prioridad y luego el mas preciso.
    int remate = -1;
    int mejorPrio = -100, mejorPrecision = -1;
    for (size_t i = 0; i < movs.size(); ++i) {
        if (movs[i].agotado()) continue;
        const double minimo = CalculadoraDanio::danioEsperado(mio, rival, movs[i]) * 0.9;
        if (minimo < rival.vida()) continue;
        const int prio = movs[i].datos().prioridad;
        const int prec = movs[i].datos().precision == 0 ? 101 : movs[i].datos().precision;
        if (prio > mejorPrio || (prio == mejorPrio && prec > mejorPrecision)) {
            remate = static_cast<int>(i); mejorPrio = prio; mejorPrecision = prec;
        }
    }
    const bool soyMasRapido = mio.velocidadEfectiva() >= rival.velocidadEfectiva();
    if (remate >= 0 && (soyMasRapido || mejorPrio > 0)) return std::make_unique<AccionAtacar>(remate);

    const double peligro = amenaza(rival, mio);

    // 2. Dormido o congelado con Cura Total: despertarse
    const TipoEstado est = mio.tipoEstado();
    if ((est == TipoEstado::Sueno || est == TipoEstado::Congelacion) && yo.mochila().cantidad("cura_total") > 0) {
        return std::make_unique<AccionUsarObjeto>("cura_total", eq.indiceActivo());
    }

    // 3. Cambiar si este duelo esta perdido y hay alguien mejor
    if (peligro >= mio.vida() && b.turno() - ultimoTurnoCambio_ > 2) {
        int mejor = -1;
        double mejorPuntaje = puntajeEnfrentamiento(mio, rival) + 0.3; // el cambio debe valer la pena
        for (int i = 0; i < eq.tamano(); ++i) {
            if (!eq.puedeEntrar(i)) continue;
            const double p = puntajeEnfrentamiento(eq.en(i), rival);
            if (amenaza(rival, eq.en(i)) < eq.en(i).vida() * 0.5 && p > mejorPuntaje) {
                mejorPuntaje = p; mejor = i;
            }
        }
        if (mejor >= 0) {
            ultimoTurnoCambio_ = b.turno() + 1;
            return std::make_unique<AccionCambiar>(mejor);
        }
    }

    // 4. Curarse si con la pocion sobrevive al siguiente golpe
    if (mio.fraccionVida() < 0.35) {
        for (const auto& [clave, cura] : {std::pair<const char*, int>{"hiperpocion", 120}, {"superpocion", 60}}) {
            if (yo.mochila().cantidad(clave) > 0 && std::min(mio.vidaMaxima(), mio.vida() + cura) > peligro * 1.1) {
                return std::make_unique<AccionUsarObjeto>(clave, eq.indiceActivo());
            }
        }
    }

    // 5. Reanimar al aliado mas fuerte si no hay peligro inmediato
    if (yo.mochila().cantidad("revivir") > 0 && peligro < mio.vida() * 0.4) {
        int mejor = -1, mejorStats = 0;
        for (int i = 0; i < eq.tamano(); ++i) {
            const Pokemon& p = eq.en(i);
            const int total = p.stats().ataque + p.stats().ataqueEsp + p.stats().velocidad;
            if (p.debilitado() && total > mejorStats) { mejorStats = total; mejor = i; }
        }
        if (mejor >= 0 && azar.probabilidad(70)) return std::make_unique<AccionUsarObjeto>("revivir", mejor);
    }

    // 6. Atacar con el mejor movimiento
    return std::make_unique<AccionAtacar>(mejorMovimiento(mio, rival));
}

} // namespace poke
