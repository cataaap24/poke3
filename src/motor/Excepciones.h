#pragma once
// ---------------------------------------------------------------------------
// Jerarquia de excepciones del juego.
//
// Todas heredan de ErrorJuego, que a su vez hereda de std::runtime_error.
// Asi quien llama puede:
//   - atrapar un error concreto (catch (const ErrorAccionInvalida&)) o
//   - atrapar cualquier error del juego (catch (const ErrorJuego&)) o
//   - atrapar cualquier excepcion estandar (catch (const std::exception&)).
// El servidor usa codigoHttp() para convertir cada error en la respuesta
// HTTP correcta sin un if por cada tipo: es polimorfismo aplicado a errores.
// ---------------------------------------------------------------------------
#include <stdexcept>
#include <string>

namespace poke {

class ErrorJuego : public std::runtime_error {
public:
    explicit ErrorJuego(const std::string& mensaje) : std::runtime_error(mensaje) {}
    virtual int codigoHttp() const { return 400; }
    virtual const char* categoria() const { return "error_juego"; }
};

// Los datos de un Pokemon o movimiento no tienen sentido (stats negativas,
// tipo desconocido, sin movimientos...).
class ErrorDatosInvalidos : public ErrorJuego {
public:
    using ErrorJuego::ErrorJuego;
    const char* categoria() const override { return "datos_invalidos"; }
};

// El jugador intento algo que las reglas no permiten (movimiento sin PP,
// cambiar a un Pokemon debilitado, usar un objeto que no tiene...).
class ErrorAccionInvalida : public ErrorJuego {
public:
    using ErrorJuego::ErrorJuego;
    const char* categoria() const override { return "accion_invalida"; }
};

// La accion es valida, pero no en este momento de la batalla (por ejemplo
// atacar cuando hay que escoger un reemplazo, o jugar una batalla terminada).
class ErrorEstadoBatalla : public ErrorJuego {
public:
    using ErrorJuego::ErrorJuego;
    int codigoHttp() const override { return 409; } // 409 Conflict
    const char* categoria() const override { return "estado_batalla"; }
};

class ErrorNoEncontrado : public ErrorJuego {
public:
    using ErrorJuego::ErrorJuego;
    int codigoHttp() const override { return 404; }
    const char* categoria() const override { return "no_encontrado"; }
};

} // namespace poke
