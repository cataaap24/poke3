#include "Objeto.h"
#include "Pokemon.h"
#include "Excepciones.h"

namespace poke {

// ---------------------------- Pocion ----------------------------
std::string Pocion::descripcion() const {
    return "Restaura " + std::to_string(curacion_) + " PS a un Pokemon.";
}

bool Pocion::puedeUsarseEn(const Pokemon& p, std::string& motivo) const {
    if (p.debilitado()) { motivo = p.nombre() + " esta debilitado. Usa Revivir."; return false; }
    if (p.vida() == p.vidaMaxima()) { motivo = p.nombre() + " ya tiene la vida completa."; return false; }
    return true;
}

std::string Pocion::usar(Pokemon& p) const {
    int curado = p.curar(curacion_);
    return "¡" + p.nombre() + " recupero " + std::to_string(curado) + " PS!";
}

// ---------------------------- Revivir ----------------------------
bool Revivir::puedeUsarseEn(const Pokemon& p, std::string& motivo) const {
    if (!p.debilitado()) { motivo = p.nombre() + " no esta debilitado."; return false; }
    return true;
}

std::string Revivir::usar(Pokemon& p) const {
    p.revivir(50);
    return "¡" + p.nombre() + " se ha reanimado!";
}

// --------------------------- CuraTotal ---------------------------
bool CuraTotal::puedeUsarseEn(const Pokemon& p, std::string& motivo) const {
    if (p.debilitado()) { motivo = p.nombre() + " esta debilitado."; return false; }
    if (p.tipoEstado() == TipoEstado::Ninguno) { motivo = p.nombre() + " no tiene ningun problema de estado."; return false; }
    return true;
}

std::string CuraTotal::usar(Pokemon& p) const {
    p.curarEstado();
    return "¡" + p.nombre() + " se ha curado por completo de su estado!";
}

// ---------------------------- Mochila ----------------------------
Mochila Mochila::inicial() {
    Mochila m;
    m.agregar(std::make_unique<Pocion>("superpocion", "Superpocion", 60), 2);
    m.agregar(std::make_unique<Pocion>("hiperpocion", "Hiperpocion", 120), 1);
    m.agregar(std::make_unique<Revivir>(), 1);
    m.agregar(std::make_unique<CuraTotal>(), 1);
    return m;
}

void Mochila::agregar(std::unique_ptr<Objeto> objeto, int cantidad) {
    if (!objeto || cantidad <= 0) return;
    for (auto& r : ranuras_) {
        if (r.objeto->clave() == objeto->clave()) { r.cantidad += cantidad; return; }
    }
    ranuras_.push_back({std::move(objeto), cantidad});
}

const Mochila::Ranura* Mochila::buscar(const std::string& clave) const {
    for (const auto& r : ranuras_) {
        if (r.objeto->clave() == clave) return &r;
    }
    return nullptr;
}

const Objeto& Mochila::objeto(const std::string& clave) const {
    const Ranura* r = buscar(clave);
    if (!r) throw ErrorAccionInvalida("No tienes el objeto '" + clave + "'");
    return *r->objeto;
}

int Mochila::cantidad(const std::string& clave) const {
    const Ranura* r = buscar(clave);
    return r ? r->cantidad : 0;
}

void Mochila::consumir(const std::string& clave) {
    for (auto& r : ranuras_) {
        if (r.objeto->clave() == clave) {
            if (r.cantidad <= 0) throw ErrorAccionInvalida("No te quedan unidades de " + r.objeto->nombre());
            --r.cantidad;
            return;
        }
    }
    throw ErrorAccionInvalida("No tienes el objeto '" + clave + "'");
}

} // namespace poke
