#pragma once
// ---------------------------------------------------------------------------
// Acciones que un jugador puede escoger en su turno: atacar, cambiar de
// Pokemon o usar un objeto.
//
// Cada accion es un objeto (patron "Comando"). La batalla guarda la accion
// de cada jugador y, cuando tiene las dos, las ordena y las ejecuta:
//   1. por prioridad (cambiar y usar objeto van primero, luego Ataque
//      Rapido, luego los ataques normales),
//   2. a igual prioridad, actua el Pokemon mas rapido.
// La batalla no sabe que tipo de accion es cada una: llama a prioridad(),
// validar() y ejecutar(), y cada clase hija hace lo suyo.
// ---------------------------------------------------------------------------
#include <memory>
#include <string>

namespace poke {

class Batalla;

class Accion {
public:
    static constexpr int PRIORIDAD_CAMBIO = 6; // mas alta que cualquier movimiento

    virtual ~Accion() = default;

    virtual int prioridad(const Batalla& b, int lado) const = 0;
    // Lanza ErrorAccionInvalida si la accion no se puede hacer ahora.
    virtual void validar(const Batalla& b, int lado) const = 0;
    virtual void ejecutar(Batalla& b, int lado) = 0;
    virtual std::string describir() const = 0;
};

class AccionAtacar : public Accion {
public:
    // indiceMovimiento = -1 cuando no quedan PP y se usa Forcejeo.
    explicit AccionAtacar(int indiceMovimiento) : indiceMovimiento_(indiceMovimiento) {}
    int prioridad(const Batalla& b, int lado) const override;
    void validar(const Batalla& b, int lado) const override;
    void ejecutar(Batalla& b, int lado) override;
    std::string describir() const override { return "atacar con el movimiento " + std::to_string(indiceMovimiento_ + 1); }
    int indiceMovimiento() const { return indiceMovimiento_; }
private:
    int indiceMovimiento_;
};

class AccionCambiar : public Accion {
public:
    explicit AccionCambiar(int indicePokemon) : indicePokemon_(indicePokemon) {}
    int prioridad(const Batalla&, int) const override { return PRIORIDAD_CAMBIO; }
    void validar(const Batalla& b, int lado) const override;
    void ejecutar(Batalla& b, int lado) override;
    std::string describir() const override { return "cambiar al Pokemon " + std::to_string(indicePokemon_ + 1); }
private:
    int indicePokemon_;
};

class AccionUsarObjeto : public Accion {
public:
    AccionUsarObjeto(std::string claveObjeto, int indicePokemon)
        : claveObjeto_(std::move(claveObjeto)), indicePokemon_(indicePokemon) {}
    int prioridad(const Batalla&, int) const override { return PRIORIDAD_CAMBIO; }
    void validar(const Batalla& b, int lado) const override;
    void ejecutar(Batalla& b, int lado) override;
    std::string describir() const override { return "usar " + claveObjeto_; }
private:
    std::string claveObjeto_;
    int indicePokemon_;
};

} // namespace poke
