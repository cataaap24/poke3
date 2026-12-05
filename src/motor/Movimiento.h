#pragma once
// ---------------------------------------------------------------------------
// Un movimiento (ataque) tal como lo describe la PokeAPI.
// ---------------------------------------------------------------------------
#include "Tipos.h"
#include <string>

namespace poke {

enum class Categoria { Fisico, Especial };

// Estados alterados que puede causar un movimiento como efecto secundario.
enum class TipoEstado { Ninguno, Quemadura, Paralisis, Veneno, Sueno, Congelacion };

std::string claveDeEstado(TipoEstado e);          // "burn", "paralysis"...
TipoEstado estadoDesdeClave(const std::string& k); // desconocido -> Ninguno

// Datos "de fabrica" de un movimiento. Es un struct (todo publico) porque
// solo agrupa datos que llegan de la API; no tiene reglas que proteger.
struct DatosMovimiento {
    int id = 0;
    std::string nombre;
    Tipo tipo = Tipo::Normal;
    Categoria categoria = Categoria::Fisico;
    int poder = 0;          // 0 no se permite: solo se usan movimientos que hacen dano
    int precision = 100;    // 0 = nunca falla (en la PokeAPI viene null)
    int pp = 10;
    int prioridad = 0;      // Ataque Rapido = +1, actua antes aunque seas mas lento
    int nivelCritico = 0;   // 0 = 1/24, 1 = 1/8, 2 = 1/2, 3+ = siempre
    TipoEstado efecto = TipoEstado::Ninguno;
    int probEfecto = 0;     // % de causar el efecto
    int drenaje = 0;        // % del dano: positivo cura al atacante, negativo es retroceso
};

// La clase si protege una regla: los PP actuales nunca bajan de 0 ni
// superan el maximo. Por eso ppActual es privado y solo cambia con usar().
class Movimiento {
public:
    explicit Movimiento(DatosMovimiento datos); // valida y lanza ErrorDatosInvalidos

    // Movimiento especial que se usa cuando no quedan PP en ningun ataque.
    static Movimiento forcejeo();

    const DatosMovimiento& datos() const { return datos_; }
    const std::string& nombre() const { return datos_.nombre; }
    Tipo tipo() const { return datos_.tipo; }
    int ppActual() const { return ppActual_; }
    int ppMaximo() const { return datos_.pp; }
    bool agotado() const { return ppActual_ <= 0; }
    bool esForcejeo() const { return esForcejeo_; }

    void usar();                     // gasta 1 PP (Forcejeo no gasta)
    void restaurarPP() { ppActual_ = datos_.pp; }

private:
    DatosMovimiento datos_;
    int ppActual_;
    bool esForcejeo_ = false;
};

} // namespace poke
