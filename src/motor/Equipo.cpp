#include "Equipo.h"
#include "Excepciones.h"

#include <algorithm>

namespace poke {

void Equipo::agregar(std::unique_ptr<Pokemon> p) {
    if (!p) throw ErrorDatosInvalidos("No se puede agregar un Pokemon vacio");
    if (tamano() >= MAX_POKEMON) {
        throw ErrorAccionInvalida("El equipo ya tiene " + std::to_string(MAX_POKEMON) + " Pokemon");
    }
    miembros_.push_back(std::move(p));
}

Pokemon& Equipo::en(int indice) {
    if (indice < 0 || indice >= tamano()) {
        throw ErrorAccionInvalida("No hay un Pokemon en la posicion " + std::to_string(indice + 1));
    }
    return *miembros_[indice];
}

// La version const reutiliza la no-const para no duplicar la validacion.
// const_cast es seguro aqui porque solo leemos y devolvemos referencia const.
const Pokemon& Equipo::en(int indice) const {
    return const_cast<Equipo*>(this)->en(indice);
}

bool Equipo::puedeEntrar(int indice) const {
    return indice >= 0 && indice < tamano() && indice != activo_ && !miembros_[indice]->debilitado();
}

void Equipo::cambiarActivo(int indice) {
    const Pokemon& p = en(indice); // valida el rango
    if (indice == activo_ && !p.debilitado()) throw ErrorAccionInvalida(p.nombre() + " ya esta en combate");
    if (p.debilitado()) throw ErrorAccionInvalida(p.nombre() + " esta debilitado y no puede luchar");
    activo_ = indice;
}

int Equipo::vivos() const {
    return static_cast<int>(std::count_if(miembros_.begin(), miembros_.end(),
                                          [](const std::unique_ptr<Pokemon>& p) { return !p->debilitado(); }));
}

} // namespace poke
