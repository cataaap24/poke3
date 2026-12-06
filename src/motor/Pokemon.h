#pragma once
// ---------------------------------------------------------------------------
// Pokemon: una criatura concreta dentro de una batalla o de una aventura.
//
// Encapsulamiento: la vida, el estado, los PP, el nivel y la experiencia son
// privados. Nadie puede escribir "vida = -50" o "nivel = 99" desde afuera;
// solo cambian con metodos que hacen cumplir las reglas (recibirDanio,
// curar, ganarExperiencia, evolucionar...). En la version original
// setNivelVida() dejaba poner cualquier valor y de ahi salian vidas
// negativas y curaciones por encima del maximo.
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
    int expBase = 100;          // experiencia que da al ser derrotado
    int nivelEvolucion = 0;     // 0 = no evoluciona por nivel
    int idEvolucion = 0;        // especie en la que evoluciona
    bool variocolor = false;    // solo cambia el sprite (shiny)
};

class Pokemon {
public:
    static constexpr int NIVEL_BATALLA = 50;
    static constexpr int MAX_MOVIMIENTOS = 4;

    // experiencia < 0 significa "la justa para ese nivel".
    explicit Pokemon(const DatosPokemon& datos, int nivel = NIVEL_BATALLA, int experiencia = -1);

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
    const Estadisticas& stats() const { return stats_; }
    int expBase() const { return expBase_; }
    bool variocolor() const { return variocolor_; }
    // Reconstruye los datos de origen (para guardar la aventura en un archivo).
    DatosPokemon datos() const;

    // --- Nivel y experiencia ---
    int nivel() const { return nivel_; }
    int experiencia() const { return exp_; }
    double progresoNivel() const;  // 0..1 dentro del nivel actual
    // Suma experiencia y devuelve los niveles alcanzados (vacio si no subio).
    std::vector<int> ganarExperiencia(int cantidad);

    // --- Evolucion ---
    int nivelEvolucion() const { return nivelEvolucion_; }
    int idEvolucion() const { return idEvolucion_; }
    bool puedeEvolucionar() const;
    // Cambia de especie conservando nivel, experiencia, movimientos y el
    // dano recibido. Lanza ErrorAccionInvalida si no corresponde.
    void evolucionar(const DatosPokemon& nuevaEspecie);

    // --- Vida ---
    int vida() const { return vida_; }
    int vidaMaxima() const { return stats_.ps; }
    bool debilitado() const { return vida_ <= 0; }
    double fraccionVida() const { return static_cast<double>(vida_) / stats_.ps; }

    int recibirDanio(int cantidad);  // devuelve el dano realmente aplicado
    int curar(int cantidad);         // devuelve lo curado; no cura debilitados
    void revivir(int porcentaje);    // solo funciona si esta debilitado
    void restaurar();                // Centro Pokemon: vida, estado y PP al maximo

    // --- Movimientos ---
    std::vector<Movimiento>& movimientos() { return movimientos_; }
    const std::vector<Movimiento>& movimientos() const { return movimientos_; }
    bool sinPP() const;              // si es true, solo puede usar Forcejeo
    void cambiarMovimientos(const std::vector<DatosMovimiento>& nuevos);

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
    static void validar(const DatosPokemon& d);
    static std::vector<Movimiento> crearMovimientos(const std::vector<DatosMovimiento>& lista, const std::string& nombre);
    void recalcularEstadisticas(); // tras subir de nivel o evolucionar

    int id_;
    std::string nombre_;
    std::vector<Tipo> tipos_;
    Estadisticas base_;
    int expBase_;
    int nivelEvolucion_;
    int idEvolucion_;
    bool variocolor_;
    int nivel_;
    int exp_;
    Estadisticas stats_;
    int vida_;
    std::vector<Movimiento> movimientos_;
    std::unique_ptr<EstadoAlterado> estado_;
};

} // namespace poke
