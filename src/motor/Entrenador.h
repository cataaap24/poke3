#pragma once
// ---------------------------------------------------------------------------
// Entrenadores: humano o controlado por la computadora.
//
// Contrato de la clase base: decidirAccion() devuelve la accion si el
// entrenador decide por si mismo, o nullptr si la decision llega desde
// afuera (la interfaz). Asi la batalla trata igual a los dos:
//
//     if (auto accion = entrenador.decidirAccion(...)) registrar(accion);
//
// y el modo "contra la CPU" y el de "dos jugadores" usan el mismo codigo.
// ---------------------------------------------------------------------------
#include "Equipo.h"
#include "Objeto.h"
#include "Accion.h"
#include "EstrategiaIA.h"

#include <memory>
#include <string>

namespace poke {

class Batalla;
class Aleatorio;

class Entrenador {
public:
    Entrenador(std::string nombre, Equipo equipo, Mochila mochila);
    virtual ~Entrenador() = default;

    const std::string& nombre() const { return nombre_; }
    Equipo& equipo() { return equipo_; }
    const Equipo& equipo() const { return equipo_; }
    Mochila& mochila() { return mochila_; }
    const Mochila& mochila() const { return mochila_; }

    virtual bool esCPU() const = 0;
    virtual std::unique_ptr<Accion> decidirAccion(const Batalla& b, int lado, Aleatorio& azar) = 0;
    // Devuelve el indice del Pokemon que entra, o -1 si lo escoge la interfaz.
    virtual int elegirReemplazo(const Batalla& b, int lado, Aleatorio& azar) = 0;

private:
    std::string nombre_;
    Equipo equipo_;
    Mochila mochila_;
};

class EntrenadorHumano : public Entrenador {
public:
    using Entrenador::Entrenador; // hereda el constructor
    bool esCPU() const override { return false; }
    std::unique_ptr<Accion> decidirAccion(const Batalla&, int, Aleatorio&) override { return nullptr; }
    int elegirReemplazo(const Batalla&, int, Aleatorio&) override { return -1; }
};

class EntrenadorCPU : public Entrenador {
public:
    // Composicion: la CPU "tiene una" estrategia. Cambiar la dificultad es
    // cambiar el objeto estrategia, no crear otra clase de entrenador.
    EntrenadorCPU(std::string nombre, Equipo equipo, Mochila mochila, std::unique_ptr<EstrategiaIA> ia);
    bool esCPU() const override { return true; }
    std::unique_ptr<Accion> decidirAccion(const Batalla& b, int lado, Aleatorio& azar) override;
    int elegirReemplazo(const Batalla& b, int lado, Aleatorio& azar) override;
    const EstrategiaIA& estrategia() const { return *ia_; }
private:
    std::unique_ptr<EstrategiaIA> ia_;
};

} // namespace poke
