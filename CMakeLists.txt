cmake_minimum_required(VERSION 3.20)
project(poke3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MINGW)
    # Incluye las bibliotecas de C++ dentro de cada .exe para que funcione
    # con doble clic, sin buscar DLLs de MinGW.
    add_link_options(-static)
endif()

if(EMSCRIPTEN)
    # El motor usa excepciones para validar reglas. Emscripten las desactiva
    # por defecto, asi que hay que pedirlas al compilar y al enlazar.
    add_compile_options(-fexceptions)
    add_link_options(-fexceptions)
endif()

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Motor del juego: toda la logica (POO), sin pantalla ni red.
# ---------------------------------------------------------------------------
add_library(motor STATIC
    src/motor/Tipos.cpp
    src/motor/Movimiento.cpp
    src/motor/EstadoAlterado.cpp
    src/motor/Pokemon.cpp
    src/motor/Equipo.cpp
    src/motor/Objeto.cpp
    src/motor/CalculadoraDanio.cpp
    src/motor/Accion.cpp
    src/motor/Entrenador.cpp
    src/motor/EstrategiaIA.cpp
    src/motor/Batalla.cpp
    src/motor/Experiencia.cpp
    src/motor/Aventura.cpp
)
target_include_directories(motor PUBLIC src/motor)

# ---------------------------------------------------------------------------
# API: rutas, JSON, historial y aventuras guardadas. La comparten el servidor
# nativo y la version WebAssembly.
# ---------------------------------------------------------------------------
add_library(api STATIC
    src/api/Api.cpp
    src/api/Serializacion.cpp
    src/api/RegistroPartidas.cpp
    src/api/RegistroAventuras.cpp
)
target_include_directories(api PUBLIC src/api)
# SYSTEM: las advertencias de las bibliotecas externas no se mezclan con las nuestras.
target_include_directories(api SYSTEM PUBLIC externo)
target_link_libraries(api PUBLIC motor)

if(EMSCRIPTEN)
    # -----------------------------------------------------------------------
    # Version WebAssembly para GitHub Pages: genera poke3.js y poke3.wasm.
    # -----------------------------------------------------------------------
    add_executable(poke3_web src/wasm/principal.cpp)
    target_link_libraries(poke3_web PRIVATE api)
    set_target_properties(poke3_web PROPERTIES OUTPUT_NAME poke3 SUFFIX ".js")
    target_link_options(poke3_web PRIVATE
        -sMODULARIZE=1
        -sEXPORT_ES6=1
        -sEXPORT_NAME=crearMotor
        -sENVIRONMENT=web
        -sALLOW_MEMORY_GROWTH=1
        -sEXPORTED_FUNCTIONS=_poke3_atender,_malloc,_free
        -sEXPORTED_RUNTIME_METHODS=ccall
    )
    return()
endif()

# ---------------------------------------------------------------------------
# Servidor local: sirve la interfaz web y expone la Api por HTTP.
# ---------------------------------------------------------------------------
add_executable(poke3
    src/servidor/main.cpp
    src/servidor/Servidor.cpp
    src/api/AlmacenArchivos.cpp
)
target_link_libraries(poke3 PRIVATE api)
# Ruta de la carpeta web, por si el ejecutable se corre desde otra carpeta
# (CLion lo corre desde cmake-build-debug).
target_compile_definitions(poke3 PRIVATE POKE3_RUTA_WEB="${CMAKE_SOURCE_DIR}/web")

find_package(Threads REQUIRED)
target_link_libraries(poke3 PRIVATE Threads::Threads)
if(WIN32)
    # httplib necesita Windows 10 o superior y la biblioteca de sockets.
    target_compile_definitions(poke3 PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(poke3 PRIVATE ws2_32)
endif()

# ---------------------------------------------------------------------------
# Pruebas
# ---------------------------------------------------------------------------
add_executable(pruebas_motor pruebas/pruebas_motor.cpp)
target_link_libraries(pruebas_motor PRIVATE motor)
add_executable(pruebas_api pruebas/pruebas_api.cpp)
target_link_libraries(pruebas_api PRIVATE api)
enable_testing()
add_test(NAME motor COMMAND pruebas_motor)
add_test(NAME api COMMAND pruebas_api)

# ---------------------------------------------------------------------------
# Version original en consola (corregida), para comparar
# ---------------------------------------------------------------------------
add_executable(poke3_consola version-consola/main.cpp)
