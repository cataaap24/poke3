#pragma once
// ---------------------------------------------------------------------------
// Estados alterados: quemadura, paralisis, veneno, sueno y congelacion.
//
// Es el mejor ejemplo de polimorfismo del motor. Cada estado cambia la
// batalla de una forma distinta:
//   - Quemadura: quita vida al final del turno y reduce el ataque fisico.
//   - Paralisis: reduce la velocidad y a veces impide moverse.
//   - Veneno:    quita vida al final del turno.
//   - Sueno:     impide moverse unos turnos y luego se despierta.
//   - Congelacion: impide moverse hasta que se descongela (20% por turno).
//
// La batalla NO pregunta "si es quemadura haz esto, si es veneno haz lo
// otro". Solo llama a los metodos virtuales y cada clase hija responde a su
// manera. Agregar un estado nuevo = una clase nueva, sin tocar la batalla.
// (Esto se conoce como el patron de diseno "Estado".)
// ---------------------------------------------------------------------------
#include "Movimiento.h"
#include "Aleatorio.h"

#include <memory>
#include <string>
#include <vector>

namespace poke {

class Pokemon;

class EstadoAlterado {
public:
    virtual ~EstadoAlterado() = default;

    virtual TipoEstado tipo() const = 0;
    virtual std::string nombre() const = 0;        // "Quemado", "Paralizado"...

    // Antes de atacar: ¿puede actuar este turno? Si no puede, escribe en
    // 'mensaje' por que (por ejemplo "esta dormido"). Por defecto si puede.
    virtual bool puedeActuar(Pokemon& p, Aleatorio& azar, std::string& mensaje);

    // Al final del turno: dano residual. Devuelve cuanto dano hizo (0 si nada).
    virtual int danioFinDeTurno(const Pokemon& p) const;

    // Multiplicadores que afectan el calculo de dano y el orden de turno.
    virtual double modificadorAtaqueFisico() const { return 1.0; }
    virtual double modificadorVelocidad() const { return 1.0; }

    // Algunos estados se curan solos (sueno, congelacion).
    virtual bool terminado() const { return false; }

    // Fabrica: crea el objeto concreto a partir del enum. Asi el resto del
    // codigo nunca necesita conocer las clases hijas.
    static std::unique_ptr<EstadoAlterado> crear(TipoEstado tipo, Aleatorio& azar);

    // Reglas de inmunidad por tipo (un Pokemon de Fuego no se quema, etc.).
    static bool esInmune(TipoEstado estado, const std::vector<Tipo>& tipos);
};

class Quemadura : public EstadoAlterado {
public:
    TipoEstado tipo() const override { return TipoEstado::Quemadura; }
    std::string nombre() const override { return "Quemado"; }
    int danioFinDeTurno(const Pokemon& p) const override;  // 1/16 de la vida maxima
    double modificadorAtaqueFisico() const override { return 0.5; }
};

class Paralisis : public EstadoAlterado {
public:
    TipoEstado tipo() const override { return TipoEstado::Paralisis; }
    std::string nombre() const override { return "Paralizado"; }
    bool puedeActuar(Pokemon& p, Aleatorio& azar, std::string& mensaje) override; // 25% no se mueve
    double modificadorVelocidad() const override { return 0.5; }
};

class Veneno : public EstadoAlterado {
public:
    TipoEstado tipo() const override { return TipoEstado::Veneno; }
    std::string nombre() const override { return "Envenenado"; }
    int danioFinDeTurno(const Pokemon& p) const override;  // 1/8 de la vida maxima
};

class Sueno : public EstadoAlterado {
public:
    explicit Sueno(int turnos) : turnosRestantes_(turnos) {}
    TipoEstado tipo() const override { return TipoEstado::Sueno; }
    std::string nombre() const override { return "Dormido"; }
    bool puedeActuar(Pokemon& p, Aleatorio& azar, std::string& mensaje) override;
    bool terminado() const override { return turnosRestantes_ <= 0; }
private:
    int turnosRestantes_;
};

class Congelacion : public EstadoAlterado {
public:
    TipoEstado tipo() const override { return TipoEstado::Congelacion; }
    std::string nombre() const override { return "Congelado"; }
    bool puedeActuar(Pokemon& p, Aleatorio& azar, std::string& mensaje) override;
    bool terminado() const override { return descongelado_; }
private:
    bool descongelado_ = false;
};

} // namespace poke
