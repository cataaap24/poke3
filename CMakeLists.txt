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

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Motor del juego: toda la logica (POO), sin pantalla ni red.
# Es una biblioteca para que el servidor y las pruebas la compartan.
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
# Servidor local: sirve la interfaz web y expone el motor como API.
# ---------------------------------------------------------------------------
add_executable(poke3
    src/servidor/main.cpp
    src/servidor/Servidor.cpp
    src/servidor/Serializacion.cpp
    src/servidor/RegistroPartidas.cpp
    src/servidor/RegistroAventuras.cpp
)
target_link_libraries(poke3 PRIVATE motor)
# SYSTEM: las advertencias de las bibliotecas externas no se mezclan con las nuestras.
target_include_directories(poke3 SYSTEM PRIVATE externo)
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
# Pruebas del motor
# ---------------------------------------------------------------------------
add_executable(pruebas_motor pruebas/pruebas_motor.cpp)
target_link_libraries(pruebas_motor PRIVATE motor)
enable_testing()
add_test(NAME motor COMMAND pruebas_motor)

# ---------------------------------------------------------------------------
# Version original en consola (corregida), para comparar
# ---------------------------------------------------------------------------
add_executable(poke3_consola version-consola/main.cpp)
