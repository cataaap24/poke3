#pragma once
// ---------------------------------------------------------------------------
// Objetos de la mochila (reemplazan el "curar 3 veces" del juego original).
//
// Clase abstracta Objeto con metodos virtuales puros: no se puede crear un
// "Objeto" generico, solo uno concreto. Cada objeto decide:
//   - sobre que Pokemon tiene sentido usarse (puedeUsarseEn)
//   - que le hace (usar)
// Pocion cura vida, Revivir levanta a un debilitado, CuraTotal quita el
// estado alterado. La Mochila y la Batalla los tratan a todos igual.
// ---------------------------------------------------------------------------
#include <memory>
#include <string>
#include <vector>

namespace poke {

class Pokemon;

class Objeto {
public:
    virtual ~Objeto() = default;
    virtual std::string clave() const = 0;
    virtual std::string nombre() const = 0;
    virtual std::string descripcion() const = 0;
    // Si no se puede usar, deja en 'motivo' la explicacion para el jugador.
    virtual bool puedeUsarseEn(const Pokemon& p, std::string& motivo) const = 0;
    // Aplica el efecto y devuelve el mensaje para la batalla.
    virtual std::string usar(Pokemon& p) const = 0;
};

class Pocion : public Objeto {
public:
    // Superpocion e Hiperpocion no son clases nuevas: hacen lo mismo con
    // otro numero. Herencia para comportamientos distintos, parametros para
    // datos distintos.
    Pocion(std::string clave, std::string nombre, int curacion)
        : clave_(std::move(clave)), nombre_(std::move(nombre)), curacion_(curacion) {}
    std::string clave() const override { return clave_; }
    std::string nombre() const override { return nombre_; }
    std::string descripcion() const override;
    bool puedeUsarseEn(const Pokemon& p, std::string& motivo) const override;
    std::string usar(Pokemon& p) const override;
private:
    std::string clave_, nombre_;
    int curacion_;
};

class Revivir : public Objeto {
public:
    std::string clave() const override { return "revivir"; }
    std::string nombre() const override { return "Revivir"; }
    std::string descripcion() const override { return "Reanima a un Pokémon debilitado con la mitad de sus PS."; }
    bool puedeUsarseEn(const Pokemon& p, std::string& motivo) const override;
    std::string usar(Pokemon& p) const override;
};

class CuraTotal : public Objeto {
public:
    std::string clave() const override { return "cura_total"; }
    std::string nombre() const override { return "Cura Total"; }
    std::string descripcion() const override { return "Cura quemaduras, parálisis, veneno, sueño y congelación."; }
    bool puedeUsarseEn(const Pokemon& p, std::string& motivo) const override;
    std::string usar(Pokemon& p) const override;
};

// La mochila guarda cada objeto con su cantidad.
class Mochila {
public:
    struct Ranura {
        std::unique_ptr<Objeto> objeto;
        int cantidad;
    };

    static Mochila inicial(); // la que recibe cada jugador al empezar

    void agregar(std::unique_ptr<Objeto> objeto, int cantidad);
    const Objeto& objeto(const std::string& clave) const; // lanza si no existe
    int cantidad(const std::string& clave) const;
    void consumir(const std::string& clave);              // lanza si no quedan
    const std::vector<Ranura>& ranuras() const { return ranuras_; }

private:
    const Ranura* buscar(const std::string& clave) const;
    std::vector<Ranura> ranuras_;
};

} // namespace poke
