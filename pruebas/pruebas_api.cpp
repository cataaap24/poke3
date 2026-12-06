// ---------------------------------------------------------------------------
// Pruebas de la Api (la misma que usan el servidor nativo y la version
// WebAssembly). Usa AlmacenMemoria, asi que no toca archivos.
// ---------------------------------------------------------------------------
#include "Api.h"

#include <iostream>

using namespace poke;
using Json = nlohmann::json;

static int aciertos = 0, fallos = 0;

#define COMPROBAR(cond)                                                                   \
    do {                                                                                  \
        if (cond) { ++aciertos; }                                                         \
        else { ++fallos; std::cerr << "  FALLO linea " << __LINE__ << ": " #cond "\n"; } \
    } while (0)

Json movimiento(int id, const char* nombre, const char* tipo, const char* categoria, int poder) {
    return {{"id", id}, {"nombre", nombre}, {"tipo", tipo}, {"categoria", categoria}, {"poder", poder},
            {"precision", 100}, {"pp", 15}};
}

Json pokemon(int id, const char* nombre, std::vector<std::string> tipos, int base, Json movs) {
    return {{"id", id}, {"nombre", nombre}, {"tipos", tipos},
            {"stats", {{"ps", base}, {"ataque", base}, {"defensa", base}, {"ataqueEsp", base},
                       {"defensaEsp", base}, {"velocidad", base}}},
            {"movimientos", movs}, {"expBase", 100}};
}

Json pikachu() {
    Json p = pokemon(25, "Pikachu", {"electric"}, 90,
                     Json::array({movimiento(85, "Rayo", "electric", "especial", 90),
                                  movimiento(98, "Ataque Rápido", "normal", "fisico", 40)}));
    p["nivelEvolucion"] = 10;
    p["idEvolucion"] = 26;
    return p;
}

Json magikarp() {
    return pokemon(129, "Magikarp", {"water"}, 20, Json::array({movimiento(33, "Placaje", "normal", "fisico", 20)}));
}

Respuesta get(Api& api, const std::string& ruta) { return api.atender("GET", ruta, ""); }
Respuesta post(Api& api, const std::string& ruta, const Json& cuerpo) { return api.atender("POST", ruta, cuerpo.dump()); }

// Juega con el primer movimiento hasta que termine. Devuelve la ultima respuesta.
Respuesta jugar(Api& api, const std::string& id, Respuesta r) {
    int guardia = 0;
    while (r.cuerpo["estado"]["fase"] != "terminada" && ++guardia < 200) {
        const Json& yo = r.cuerpo["estado"]["jugadores"][0];
        if (yo["necesitaReemplazo"]) {
            int i = 0;
            for (; i < static_cast<int>(yo["equipo"].size()); ++i) if (yo["equipo"][i]["vida"] > 0) break;
            r = post(api, "/api/batallas/" + id + "/reemplazo", {{"lado", 0}, {"pokemon", i}});
        } else {
            r = post(api, "/api/batallas/" + id + "/accion", {{"lado", 0}, {"tipo", "atacar"}, {"movimiento", 0}});
        }
        if (r.estado != 200) break;
    }
    return r;
}

void pruebaRutas() {
    std::cout << "Rutas y errores...\n";
    AlmacenMemoria almacen;
    Api api(almacen);
    COMPROBAR(get(api, "/api/salud").estado == 200);
    COMPROBAR(get(api, "/api/nada").estado == 404);
    COMPROBAR(get(api, "/otra").estado == 404);
    COMPROBAR(api.atender("POST", "/api/batallas", "{malo").estado == 400);
    COMPROBAR(get(api, "/api/batallas/b1x1").estado == 404);
    COMPROBAR(get(api, "/api/batallas/..%2F").estado == 404);
    Respuesta r = post(api, "/api/batallas", {{"modo", "cpu"}, {"jugadores", Json::array({{{"nombre", "A"}, {"equipo", Json::array({magikarp()})}}})}});
    COMPROBAR(r.estado == 400 && r.cuerpo["error"] == "Se necesitan 2 jugadores");
}

void pruebaBatalla() {
    std::cout << "Batalla por la Api...\n";
    AlmacenMemoria almacen;
    Api api(almacen);
    Respuesta r = post(api, "/api/batallas",
                       {{"modo", "cpu"}, {"dificultad", "normal"},
                        {"jugadores", Json::array({{{"nombre", "Cata"}, {"equipo", Json::array({pikachu()})}},
                                                   {{"nombre", "Rival"}, {"equipo", Json::array({magikarp()})}}})}});
    COMPROBAR(r.estado == 201);
    const std::string id = r.cuerpo["estado"]["id"];
    r = jugar(api, id, r);
    COMPROBAR(r.cuerpo["estado"]["fase"] == "terminada");
    COMPROBAR(r.cuerpo["estado"]["ganador"] == 0); // Pikachu contra Magikarp
    Json h = get(api, "/api/historial").cuerpo;
    COMPROBAR(h["partidas"].size() == 1 && h["jugadores"][0]["victorias"] == 1);
    COMPROBAR(almacen.leer("partidas").has_value()); // quedo guardado
}

void pruebaAventura() {
    std::cout << "Aventura por la Api...\n";
    AlmacenMemoria almacen;
    {
        Api api(almacen);
        // Nombre con espacio, codificado en la consulta
        COMPROBAR(get(api, "/api/aventura?jugador=Cata%20P").cuerpo["aventura"].is_null());
        Respuesta r = post(api, "/api/aventura", {{"jugador", "Cata P"}, {"equipo", Json::array({pikachu()})}});
        COMPROBAR(r.estado == 201 && r.cuerpo["aventura"]["equipo"][0]["nivel"] == Aventura::NIVEL_INICIAL);
        COMPROBAR(get(api, "/api/aventura?jugador=cata+p").cuerpo["aventura"]["jugador"] == "Cata P");

        r = post(api, "/api/aventura/combate", {{"jugador", "Cata P"}, {"rival", Json::array({magikarp(), magikarp()})}});
        COMPROBAR(r.estado == 201);
        COMPROBAR(r.cuerpo["estado"]["jugadores"][1]["equipo"][0]["nivel"] == Aventura::etapas()[0].nivel);
        const std::string id = r.cuerpo["estado"]["id"];
        COMPROBAR(get(api, "/api/aventura?jugador=Cata P").cuerpo["aventura"]["enCombate"] == true);

        r = jugar(api, id, r);
        COMPROBAR(r.cuerpo.contains("resultado") && r.cuerpo["resultado"]["victoria"] == true);
        COMPROBAR(r.cuerpo["aventura"]["etapa"] == 1);
        COMPROBAR(r.cuerpo["aventura"]["equipo"][0]["nivel"] >= 10);
        // Ya puede evolucionar (nivel 10) y la Api lo informa
        COMPROBAR(!r.cuerpo["resultado"]["evoluciones"].empty());
        COMPROBAR(get(api, "/api/batallas/" + id).estado == 200); // el estado final sigue disponible

        Json raichu = pikachu();
        raichu["id"] = 26; raichu["nombre"] = "Raichu"; raichu["nivelEvolucion"] = 0; raichu["idEvolucion"] = 0;
        r = post(api, "/api/aventura/evolucionar", {{"jugador", "Cata P"}, {"indice", 0}, {"pokemon", raichu}});
        COMPROBAR(r.estado == 200 && r.cuerpo["aventura"]["equipo"][0]["nombre"] == "Raichu");
        r = post(api, "/api/aventura/recompensa", {{"jugador", "Cata P"}, {"pokemon", magikarp()}});
        COMPROBAR(r.estado == 200 && r.cuerpo["aventura"]["equipo"].size() == 2);
        r = post(api, "/api/aventura/primero", {{"jugador", "Cata P"}, {"indice", 1}});
        COMPROBAR(r.cuerpo["aventura"]["equipo"][0]["nombre"] == "Magikarp");

        // Combate abandonado: vuelve a como estaba
        r = post(api, "/api/aventura/combate", {{"jugador", "Cata P"}, {"rival", Json::array({magikarp()})}});
        COMPROBAR(r.estado == 201);
        r = post(api, "/api/aventura/abandonar", {{"jugador", "Cata P"}});
        COMPROBAR(r.cuerpo["aventura"]["enCombate"] == false && r.cuerpo["aventura"]["equipo"].size() == 2);
    }
    // Otra Api con el mismo almacen = reiniciar el programa: el progreso sigue
    Api otra(almacen);
    Json a = get(otra, "/api/aventura?jugador=Cata%20P").cuerpo["aventura"];
    COMPROBAR(a["etapa"] == 1 && a["equipo"].size() == 2 && a["equipo"][1]["nombre"] == "Raichu");
}

int main() {
    pruebaRutas();
    pruebaBatalla();
    pruebaAventura();
    std::cout << "\n" << aciertos << " comprobaciones correctas, " << fallos << " fallidas\n";
    return fallos == 0 ? 0 : 1;
}
