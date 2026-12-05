#pragma once
// ---------------------------------------------------------------------------
// Traduccion entre JSON (lo que viaja por HTTP) y los objetos del motor.
//
// El motor no sabe nada de JSON ni de HTTP: esa es la idea de mantenerlo
// separado. Toda la conversion vive aqui, en el borde del programa.
// ---------------------------------------------------------------------------
#include "Batalla.h"
#include "Excepciones.h"

#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace poke::json {

using Json = nlohmann::json;

// Entrada (navegador -> motor). Lanzan ErrorDatosInvalidos si falta algo.
DatosPokemon pokemonDesdeJson(const Json& j);
Equipo equipoDesdeJson(const Json& lista);
std::unique_ptr<Accion> accionDesdeJson(const Json& j); // "rendirse" no es Accion: lo maneja el servidor

// Salida (motor -> navegador)
Json aJson(const Evento& e);
Json aJson(const std::vector<Evento>& eventos);
Json aJson(const Pokemon& p);
Json estadoBatalla(const Batalla& b, const std::string& id);

// Lee un campo obligatorio y, si falta o tiene otro tipo, lanza
// ErrorDatosInvalidos con un mensaje claro (en vez del error generico de
// la biblioteca JSON).
template <typename T>
T campo(const Json& j, const char* nombre) {
    if (!j.is_object() || !j.contains(nombre)) {
        throw ErrorDatosInvalidos(std::string("Falta el campo '") + nombre + "'");
    }
    try {
        return j.at(nombre).get<T>();
    } catch (const nlohmann::json::exception&) {
        throw ErrorDatosInvalidos(std::string("El campo '") + nombre + "' tiene un tipo incorrecto");
    }
}

} // namespace poke::json
