// ---------------------------------------------------------------------------
// Version WebAssembly (la que corre en GitHub Pages).
//
// GitHub Pages solo sirve archivos: no puede ejecutar el servidor en C++.
// Por eso el mismo motor y la misma Api se compilan con Emscripten a
// WebAssembly y corren dentro del navegador. JavaScript llama a
// poke3_atender() con (metodo, ruta, cuerpo), exactamente lo que recibiria
// el servidor por HTTP, y recibe la misma respuesta.
//
// Lo unico distinto es donde se guarda: en vez de archivos, localStorage.
// ---------------------------------------------------------------------------
#include "Api.h"

#include <emscripten/emscripten.h>

#include <cstdlib>
#include <string>

// Funciones de JavaScript que usan los EM_JS de abajo.
EM_JS_DEPS(poke3_dependencias, "$stringToNewUTF8,$UTF8ToString");

namespace {

// --- Puente con JavaScript (EM_JS escribe una funcion JS dentro del C++) ---
EM_JS(char*, js_leer, (const char* clave), {
    try {
        const v = localStorage.getItem('poke3:motor:' + UTF8ToString(clave));
        return v === null ? 0 : stringToNewUTF8(v);
    } catch (e) {
        return 0;
    }
});

EM_JS(void, js_escribir, (const char* clave, const char* valor), {
    try {
        localStorage.setItem('poke3:motor:' + UTF8ToString(clave), UTF8ToString(valor));
    } catch (e) {
        console.warn('No se pudo guardar en el navegador', e);
    }
});

// Tercera implementacion de Almacen (las otras: archivos y memoria).
class AlmacenNavegador : public poke::Almacen {
public:
    std::optional<std::string> leer(const std::string& clave) const override {
        char* texto = js_leer(clave.c_str());
        if (!texto) return std::nullopt;
        std::string copia(texto);
        std::free(texto); // stringToNewUTF8 reserva memoria con malloc: la liberamos aqui
        return copia;
    }
    void escribir(const std::string& clave, const std::string& contenido) override {
        js_escribir(clave.c_str(), contenido.c_str());
    }
};

// Se crean una sola vez, la primera vez que JavaScript llama.
poke::Api& api() {
    static AlmacenNavegador almacen;
    static poke::Api instancia(almacen);
    return instancia;
}

} // namespace

extern "C" {

// Devuelve {"estado": 200, "cuerpo": {...}} como texto JSON. El texto vive
// hasta la siguiente llamada (JavaScript lo copia de inmediato).
EMSCRIPTEN_KEEPALIVE const char* poke3_atender(const char* metodo, const char* ruta, const char* cuerpo) {
    static std::string salida;
    const poke::Respuesta r = api().atender(metodo, ruta, cuerpo ? cuerpo : "");
    salida = nlohmann::json{{"estado", r.estado}, {"cuerpo", r.cuerpo}}.dump();
    return salida.c_str();
}

} // extern "C"
