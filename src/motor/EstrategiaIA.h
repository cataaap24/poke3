#pragma once
// ---------------------------------------------------------------------------
// Inteligencia de la CPU (patron "Estrategia").
//
//   Facil:   ataca con un movimiento al azar. Nunca usa objetos.
//   Normal:  casi siempre usa el ataque que mas dano hace, y se cura si
//            esta muy debil.
//   Dificil: remata si puede debilitarte, cambia de Pokemon cuando va a
//            perder el duelo, se cura en buen momento y reanima aliados.
//
// La CPU solo ve la batalla como const Batalla&: puede leer el estado
// pero no tocarlo, y no puede ver que escogio el jugador en este turno.
// ---------------------------------------------------------------------------
#include "Accion.h"

#include <memory>
#include <string>

namespace poke {

class Batalla;
class Aleatorio;
class Pokemon;

enum class Dificultad { Facil, Normal, Dificil };
Dificultad dificultadDesdeClave(const std::string& clave); // "facil", "normal", "dificil"
std::string claveDeDificultad(Dificultad d);

class EstrategiaIA {
public:
    virtual ~EstrategiaIA() = default;
    virtual Dificultad dificultad() const = 0;
    virtual std::unique_ptr<Accion> decidir(const Batalla& b, int lado, Aleatorio& azar) = 0;
    // Por defecto escoge el Pokemon con mejor enfrentamiento contra el rival.
    virtual int elegirReemplazo(const Batalla& b, int lado, Aleatorio& azar);

    static std::unique_ptr<EstrategiaIA> crear(Dificultad d);

protected:
    // Utilidades para las clases hijas (protected: visibles para ellas,
    // ocultas para el resto del programa).
    static int mejorMovimiento(const Pokemon& atacante, const Pokemon& defensor, double* danioOut = nullptr);
    static int movimientoAlAzar(const Pokemon& atacante, Aleatorio& azar);
    static double amenaza(const Pokemon& atacante, const Pokemon& defensor); // mayor dano esperado
    static double puntajeEnfrentamiento(const Pokemon& mio, const Pokemon& rival);
};

class IAFacil : public EstrategiaIA {
public:
    Dificultad dificultad() const override { return Dificultad::Facil; }
    std::unique_ptr<Accion> decidir(const Batalla& b, int lado, Aleatorio& azar) override;
    int elegirReemplazo(const Batalla& b, int lado, Aleatorio& azar) override;
};

class IANormal : public EstrategiaIA {
public:
    Dificultad dificultad() const override { return Dificultad::Normal; }
    std::unique_ptr<Accion> decidir(const Batalla& b, int lado, Aleatorio& azar) override;
};

class IADificil : public EstrategiaIA {
public:
    Dificultad dificultad() const override { return Dificultad::Dificil; }
    std::unique_ptr<Accion> decidir(const Batalla& b, int lado, Aleatorio& azar) override;
private:
    int ultimoTurnoCambio_ = -10; // evita que cambie de Pokemon todos los turnos
};

} // namespace poke
