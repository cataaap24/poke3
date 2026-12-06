#pragma once
// ---------------------------------------------------------------------------
// Equipo: los Pokemon de un entrenador y cual esta peleando ahora.
// ---------------------------------------------------------------------------
#include "Pokemon.h"

#include <memory>
#include <vector>

namespace poke {

class Equipo {
public:
    static constexpr int MAX_POKEMON = 6;

    // El equipo es DUENO de sus Pokemon (unique_ptr). Al destruirse el
    // equipo se destruyen ellos, sin delete manual. Se reciben por valor
    // con std::move: quien llama entrega la propiedad.
    void agregar(std::unique_ptr<Pokemon> p);

    int tamano() const { return static_cast<int>(miembros_.size()); }
    bool vacio() const { return miembros_.empty(); }

    Pokemon& en(int indice);               // lanza ErrorAccionInvalida si no existe
    const Pokemon& en(int indice) const;

    int indiceActivo() const { return activo_; }
    Pokemon& activo() { return en(activo_); }
    const Pokemon& activo() const { return en(activo_); }

    // Cambia el Pokemon que pelea. Valida que exista, que no este
    // debilitado y que no sea el mismo que ya esta peleando.
    void cambiarActivo(int indice);
    bool puedeEntrar(int indice) const;    // misma regla, sin lanzar excepcion

    // Entre combates (Centro Pokemon): todos curados y el primero al frente.
    void restaurarTodos();
    // Mueve un Pokemon a la primera posicion: es el que sale al empezar.
    void ponerPrimero(int indice);

    int vivos() const;
    bool todosDebilitados() const { return vivos() == 0; }

private:
    std::vector<std::unique_ptr<Pokemon>> miembros_;
    int activo_ = 0;
};

} // namespace poke
