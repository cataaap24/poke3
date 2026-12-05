#pragma once
// ---------------------------------------------------------------------------
// Pokemon: una criatura concreta dentro de una batalla.
//
// Encapsulamiento: la vida, el estado y los PP son privados. Nadie puede
// escribir "vida = -50" desde afuera; solo se cambian con recibirDanio(),
// curar() o revivir(), que hacen cumplir las reglas (la vida queda entre 0 y
// el maximo, un debilitado no se cura con pocion, etc.). En la version
// original setNivelVida() dejaba poner cualquier valor y de ahi salian
// vidas negativas y curaciones por encima del maximo.
// ---------------------------------------------------------------------------
#include "Tipos.h"
#include "Movimiento.h"
#include "Estadisticas.h"
#include "EstadoAlterado.h"

#include <memory>
#include <ostream>
#include <string>
#include <vector>

namespace poke {

// Lo que llega de la PokeAPI (ya traducido por el navegador).
struct DatosPokemon {
    int id = 0;
    std::string nombre;
    std::vector<Tipo> tipos;
    Estadisticas base;
    std::vector<DatosMovimiento> movimientos;
};

class Pokemon {
public:
    static constexpr int NIVEL_BATALLA = 50;
    static constexpr int MAX_MOVIMIENTOS = 4;

    explicit Pokemon(const DatosPokemon& datos, int nivel = NIVEL_BATALLA);

    // Un Pokemon es unico: no se copia (tiene un unique_ptr a su estado).
    // Si se pudiera copiar, el equipo podria tener "dos Pikachu" que en
    // realidad son el mismo, y curar a uno no curaria al otro.
    Pokemon(const Pokemon&) = delete;
    Pokemon& operator=(const Pokemon&) = delete;

    // --- Datos de la especie ---
    int id() const { return id_; }
    const std::string& nombre() const { return nombre_; }
    const std::vector<Tipo>& tipos() const { return tipos_; }
    bool tieneTipo(Tipo t) const;
    int nivel() const { return nivel_; }
    const Estadisticas& stats() const { return stats_; }

    // --- Vida ---
    int vida() const { return vida_; }
    int vidaMaxima() const { return stats_.ps; }
    bool debilitado() const { return vida_ <= 0; }
    double fraccionVida() const { return static_cast<double>(vida_) / stats_.ps; }

    int recibirDanio(int cantidad);  // devuelve el dano realmente aplicado
    int curar(int cantidad);         // devuelve lo curado; no cura debilitados
    void revivir(int porcentaje);    // solo funciona si esta debilitado

    // --- Movimientos ---
    std::vector<Movimiento>& movimientos() { return movimientos_; }
    const std::vector<Movimiento>& movimientos() const { return movimientos_; }
    bool sinPP() const;              // si es true, solo puede usar Forcejeo

    // --- Estado alterado ---
    // Se devuelve un puntero "observador" (no es dueno): quien lo recibe
    // puede usarlo pero no borrarlo. El dueno sigue siendo el Pokemon.
    EstadoAlterado* estado() const { return estado_.get(); }
    TipoEstado tipoEstado() const { return estado_ ? estado_->tipo() : TipoEstado::Ninguno; }
    // false si ya tiene un estado, es inmune por tipo o esta debilitado.
    bool aplicarEstado(TipoEstado tipo, Aleatorio& azar);
    void curarEstado() { estado_.reset(); }

    // Velocidad real (la paralisis la reduce a la mitad).
    int velocidadEfectiva() const;

    // Sobrecarga del operador << para poder escribir: std::cout << pikachu;
    // Es friend porque necesita leer los atributos privados directamente y
    // no es un metodo de la clase (el operando izquierdo es el ostream).
    friend std::ostream& operator<<(std::ostream& os, const Pokemon& p);

private:
    int id_;
    std::string nombre_;
    std::vector<Tipo> tipos_;
    int nivel_;
    Estadisticas stats_;
    int vida_;
    std::vector<Movimiento> movimientos_;
    std::unique_ptr<EstadoAlterado> estado_;
};

} // namespace poke
