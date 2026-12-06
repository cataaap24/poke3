# Poke3

Juego de batallas Pokémon por turnos con **toda la lógica en C++17 y programación orientada a objetos**. Los Pokémon, sus estadísticas, movimientos, evoluciones, sprites y gritos vienen de la [PokeAPI](https://pokeapi.co).

**[Jugar en línea](https://cataaap24.github.io/poke3/)**: el motor C++ compilado a WebAssembly corre dentro de tu navegador.

![Batalla en la arena de roca: Gengar usa Bola Sombra y el daño salta en números sobre Beldum](docs/capturas/batalla.png)

Empezó como un proyecto de clase en consola. Esa versión, con sus errores corregidos, sigue en [`version-consola/`](version-consola/main.cpp).

## Qué tiene

- **Modo aventura**: escoges un inicial y vences a 8 líderes; tus Pokémon ganan experiencia, suben de nivel, aprenden movimientos y evolucionan con sus cadenas de evolución reales. El progreso se guarda.
- **Contra la CPU** en tres dificultades, o **dos jugadores** en el mismo computador. En dos jugadores el campo gira para que cada quien vea a su Pokémon de espaldas.
- Equipos de 1 a 6 Pokémon reales (los 1025), con sus movimientos en español.
- Tabla de tipos completa, STAB, golpes críticos, precisión, prioridad y velocidad.
- Estados alterados: quemadura, parálisis, veneno, sueño y congelación.
- Mochila con Superpoción, Hiperpoción, Revivir y Cura Total.
- Pantalla VS al empezar, arenas que cambian según el tipo del rival, números de daño, íconos propios para los 18 tipos y medallas por líder.
- Gritos reales de cada Pokémon, efectos de sonido y Pokémon variocolor (1 en 64).
- Historial de partidas con victorias por jugador.

## Capturas

| | |
| --- | --- |
| ![Pantalla de inicio con los tres modos de juego](docs/capturas/inicio.png) | ![Pantalla VS al empezar el combate](docs/capturas/vs.png) |
| Inicio: contra la CPU, dos jugadores o aventura. | Cada combate empieza con la pantalla VS. |
| ![Armado del equipo con la ficha de Garchomp](docs/capturas/equipo.png) | ![Ataques con el color y el ícono de su tipo](docs/capturas/movimientos.png) |
| Armar el equipo: estadísticas y movimientos reales de la PokeAPI. | Cada ataque muestra su tipo, poder, PP y si es eficaz contra el rival. |
| ![Dos jugadores: el campo girado para el segundo jugador](docs/capturas/dos-jugadores.png) | ![Mapa de la aventura con medallas y el equipo evolucionado](docs/capturas/aventura.png) |
| Dos jugadores: le toca a Beto y el campo gira hacia su lado. | Aventura: medallas por tipo y un equipo que sube de nivel. |
| ![Combusken evoluciona en Blaziken](docs/capturas/evolucion.png) | ![Elegir un Pokémon nuevo para el equipo](docs/capturas/recompensa.png) |
| Evolución real: Combusken evoluciona en Blaziken y aprende movimientos nuevos. | Después de cada victoria se une un Pokémon nuevo. |

<p align="center"><img src="docs/capturas/movil.png" width="300" alt="La batalla en un celular, en la arena de planta"></p>

## Jugar en tu computador (CLion)

1. Clona el repositorio y ábrelo en CLion (**File > Open**, carpeta `poke3`).
2. CLion detecta el `CMakeLists.txt` solo. Si pregunta por el toolchain, usa el **MinGW** que trae CLion.
3. Escoge la configuración **poke3** y dale a **Run**.
4. Se abre el navegador en `http://localhost:8080`. Si no se abre solo, copia esa dirección.

Necesitas internet mientras juegas, porque los Pokémon se descargan de la PokeAPI. Lo que ya descargaste queda guardado en el navegador.

| Opción del ejecutable | Para qué sirve |
| --- | --- |
| `--puerto 9000` | Empezar en otro puerto. Si está ocupado, prueba con los 9 siguientes |
| `--sin-navegador` | No abrir el navegador automáticamente |

Desde la terminal:

```bash
cmake -S . -B build
cmake --build build
./build/poke3            # en Windows: build\poke3.exe
```

## Modo aventura

1. En el inicio escoge **Aventura** y escribe tu nombre: con ese nombre se guarda tu progreso.
2. Escoge a tu compañero entre los tres iniciales (puedes ver los de cualquier generación). Empieza a nivel 8.
3. Desafía a los líderes en orden. Cada uno usa Pokémon de su tipo, con más nivel, más Pokémon y mejor estrategia que el anterior:

| Líder | Tipo | Nivel | Pokémon | Estrategia |
| --- | --- | --- | --- | --- |
| Selene | Roca | 7 | 2 | Fácil |
| Marino | Agua | 12 | 2 | Fácil |
| Teo | Eléctrico | 17 | 3 | Normal |
| Flora | Planta | 22 | 3 | Normal |
| Kira | Veneno | 28 | 4 | Normal |
| Luna | Psíquico | 34 | 4 | Normal |
| Ígor | Fuego | 40 | 5 | Difícil |
| Dana | Dragón | 46 | 6 | Difícil |

- **Experiencia**: cada rival debilitado da experiencia con la fórmula de los juegos. El que está peleando recibe toda y el resto del equipo la mitad.
- **Movimientos**: al subir de nivel aprenden los movimientos reales de su especie para ese nivel (según la PokeAPI). Si ya saben cuatro, el nuevo reemplaza al más débil solo si es mejor. También puedes cambiarlos a mano con **Movimientos**.
- **Evolución**: cuando llegan al nivel de su cadena de evolución real, evolucionan después del combate. Las que en los juegos son por piedra, intercambio o amistad se convierten en una evolución por nivel.
- **Recompensa**: después de cada victoria puedes sumar uno de tres Pokémon al equipo (hasta 6).
- **Si pierdes**: el equipo se cura, conserva la experiencia ganada y repites al mismo líder. Los Pokémon que van muy atrasados entrenan un poco para que nadie quede atascado.
- El progreso se guarda entre combates (en `aventuras.json` si juegas desde CLion, o en tu navegador si juegas en línea). Si cierras el juego en pleno combate, al volver estás como antes de ese combate.

## Cómo está hecho

```
                    ┌────────────── Interfaz web (web/) ──────────────┐
                    │ HTML, CSS y JavaScript sin frameworks           │
                    │ Descarga los Pokémon de la PokeAPI              │
                    └──────────────────────┬──────────────────────────┘
                                           │ método, ruta y cuerpo JSON
              ┌────────────────────────────┴────────────────────────────┐
   En tu computador (CLion)                                  En línea (GitHub Pages)
   src/servidor/: servidor HTTP con httplib                  src/wasm/: el mismo C++ en WebAssembly
   guarda en archivos .json                                  guarda en el navegador
              └────────────────────────────┬────────────────────────────┘
                                           │
                       src/api/: rutas, JSON, historial, aventuras
                                           │
                 src/motor/: Pokémon, batalla, IA, experiencia, aventura
```

**Todas las reglas las decide C++**: quién ataca primero, cuánto daño hace, si falla, si quema, qué hace la CPU, cuánta experiencia gana cada uno y cuándo evoluciona. La página solo muestra los eventos que devuelve el motor.

GitHub Pages solo sirve archivos y no puede ejecutar un servidor. Por eso, en cada `push` a `main`, [GitHub Actions](.github/workflows/pages.yml) corre las pruebas, compila el motor y la API a WebAssembly con Emscripten y publica el sitio. Al abrir la página, `web/js/api.js` busca el servidor nativo; si no lo encuentra, carga el motor WebAssembly y le pasa exactamente las mismas peticiones.

La PokeAPI se consulta desde el navegador y no desde C++ porque usa HTTPS, y en C++ con MinGW eso exige instalar OpenSSL en Windows.

```
poke3/
  src/motor/        La lógica del juego, sin pantallas, red ni archivos.
  src/api/          Rutas, JSON y guardado; la comparten las dos versiones.
  src/servidor/     Servidor HTTP local (versión de CLion).
  src/wasm/         Punto de entrada de la versión WebAssembly.
  web/              La interfaz.
  pruebas/          Pruebas del motor y de la API.
  version-consola/  El juego original de consola, corregido.
  externo/          cpp-httplib y nlohmann/json (un solo archivo cada una, licencia MIT).
```

## Dónde está cada concepto de POO

| Concepto | Dónde verlo |
| --- | --- |
| **Encapsulamiento** | `Pokemon`: la vida, el estado y los PP son privados. Solo cambian con `recibirDanio()`, `curar()` y `revivir()`, que no dejan vidas negativas ni curar por encima del máximo. `Movimiento` protege los PP igual. |
| **Transferencia de propiedad** (`std::move`) | La `Aventura` es dueña del equipo entre combates. Al empezar un combate se lo *presta* a la `Batalla` con `std::move` y al terminar lo recupera con `Batalla::devolverEntrenador()`, que devuelve un `unique_ptr`. Nunca hay dos objetos creyéndose dueños de los mismos Pokémon. |
| **Garantía fuerte ante excepciones** | `Pokemon::cambiarMovimientos()` arma la lista nueva completa antes de reemplazar la vieja: si un movimiento es inválido, el Pokémon queda exactamente como estaba. |
| **Abstracción** (clases abstractas) | `EstadoAlterado`, `Objeto`, `Accion`, `Entrenador` y `EstrategiaIA` tienen métodos virtuales puros: no se pueden crear "en genérico", solo sus clases hijas. |
| **Herencia** | `Quemadura`, `Paralisis`, `Veneno`, `Sueno` y `Congelacion` heredan de `EstadoAlterado`. `Pocion`, `Revivir` y `CuraTotal` de `Objeto`. `EntrenadorHumano` y `EntrenadorCPU` de `Entrenador`. `IAFacil`, `IANormal` e `IADificil` de `EstrategiaIA`. Las excepciones forman su propia jerarquía. |
| **Polimorfismo** | La batalla llama `estado->puedeActuar()`, `estado->danioFinDeTurno()`, `objeto->usar()`, `accion->ejecutar()` o `entrenador->decidirAccion()` sin saber cuál clase concreta tiene. Cada una responde a su manera. |
| **Composición** | `Batalla` tiene dos `Entrenador`; cada `Entrenador` tiene un `Equipo` y una `Mochila`; cada `Pokemon` tiene sus `Movimiento` y su `EstadoAlterado`. `EntrenadorCPU` *tiene una* `EstrategiaIA` en vez de heredar de ella. |
| **Excepciones propias** | `Excepciones.h`: `ErrorJuego` y sus hijas (`ErrorDatosInvalidos`, `ErrorAccionInvalida`, `ErrorEstadoBatalla`, `ErrorNoEncontrado`). Cada una sabe su código HTTP, así que la `Api` las atrapa todas con un solo `catch`. |
| **friend** | `Batalla` declara amigas a las tres acciones: son las únicas que pueden modificarla por dentro. La IA solo recibe `const Batalla&` y no puede tocar nada. `Pokemon` usa `friend` para sobrecargar `operator<<`. |
| **Sobrecarga** | `operator<<` para imprimir un `Pokemon`; `efectividad()` acepta un tipo o una lista de tipos. |
| **Memoria con punteros inteligentes** | `std::unique_ptr` en todo el motor: no hay ni un `delete` manual. Las clases que no tiene sentido copiar (`Pokemon`, `Batalla`) prohíben la copia con `= delete`. |
| **Patrones de diseño** | Estado (`EstadoAlterado`), Estrategia (`EstrategiaIA`), Comando (`Accion`) y Fábrica (`EstadoAlterado::crear`, `EstrategiaIA::crear`). |
| **Interfaz y adaptadores** | `Almacen` es una interfaz pura con tres implementaciones: `AlmacenArchivos` (archivos .json), `AlmacenNavegador` (localStorage en WebAssembly) y `AlmacenMemoria` (pruebas). Los registros no saben dónde guardan. Del mismo modo, `Servidor` (HTTP) y `principal.cpp` (WebAssembly) son adaptadores delgados de la misma `Api`. |
| **Constructor delegado y clases de utilidad** | `Aventura` tiene dos constructores y el de aventura nueva delega en el de aventura cargada, así la validación vive en un solo lugar. `Experiencia` y `CalculadoraDanio` solo tienen métodos `static`. |

En la versión original cada tipo era una subclase (`PokemonFuego`, `PokemonAgua`). Con 18 tipos y Pokémon de dos tipos a la vez harían falta cientos de clases, y el tipo no cambia el comportamiento, solo un número en una tabla. Por eso ahora el tipo es un dato y la herencia se usa donde sí hay comportamiento distinto.

## Reglas del combate

- Todos los Pokémon pelean a **nivel 50** con estadísticas calculadas con la fórmula oficial (IV 31, EV 0), para que la pelea sea pareja.
- Daño: `((2 × Nivel / 5 + 2) × Poder × Ataque / Defensa) / 50 + 2`, multiplicado por un factor aleatorio (0,85 a 1), STAB (×1,5), efectividad de tipos, crítico (×1,5) y quemadura (×0,5 en ataques físicos).
- Orden del turno: cambiar de Pokémon y usar objetos van primero; luego los movimientos con prioridad (como Ataque Rápido); a igual prioridad, el más veloz. La parálisis reduce la velocidad a la mitad.
- Se excluyen los movimientos con reglas que el motor no simula todavía (Hiperrayo, Rayo Solar, Explosión, Enfado, Golpe Bajo y similares), porque sin esas reglas quedarían demasiado fuertes.

## Pruebas

En CLion corre las configuraciones **pruebas_motor** y **pruebas_api**, o desde la terminal:

```bash
ctest --test-dir build --output-on-failure
```

- `pruebas_motor` (950 comprobaciones): tabla de tipos, estadísticas, daño, objetos, cientos de batallas completas contra las tres dificultades, experiencia, evolución y aventuras enteras simuladas.
- `pruebas_api` (29 comprobaciones): rutas, errores, una batalla y una aventura completas por la API, y que el progreso sobreviva a un reinicio.

GitHub Actions corre las dos en cada `push`.

## API del motor

La misma API responde por HTTP (servidor nativo) y desde WebAssembly (en línea). Todas las respuestas son JSON. Los errores vienen como `{"error": "mensaje", "categoria": "..."}`.

| Método y ruta | Cuerpo | Respuesta |
| --- | --- | --- |
| `GET /api/salud` | | `{ok, juego, version}` |
| `POST /api/batallas` | `{modo: "cpu" o "local", dificultad, jugadores: [{nombre, equipo: [...]}, {...}]}` | `201 {estado, eventos}` |
| `GET /api/batallas/{id}` | | `{estado}` |
| `POST /api/batallas/{id}/accion` | `{lado, tipo: "atacar", movimiento}`, `{lado, tipo: "cambiar", pokemon}`, `{lado, tipo: "objeto", objeto, pokemon}` o `{lado, tipo: "rendirse"}` | `{estado, eventos}` |
| `POST /api/batallas/{id}/reemplazo` | `{lado, pokemon}` | `{estado, eventos}` |
| `GET /api/historial` | | `{partidas, jugadores}` |
| `GET /api/aventura?jugador=Cata` | | `{aventura}` (`null` si no hay ninguna guardada) |
| `POST /api/aventura` | `{jugador, equipo: [inicial]}` | `201 {aventura}` |
| `POST /api/aventura/combate` | `{jugador, rival: [...]}` | `201 {estado, eventos}`; al terminar, la respuesta de la última acción trae `resultado` y `aventura` |
| `POST /api/aventura/evolucionar` | `{jugador, indice, pokemon}` | `{aventura}` |
| `POST /api/aventura/movimientos` | `{jugador, indice, movimientos}` | `{aventura}` |
| `POST /api/aventura/recompensa` | `{jugador, pokemon}` (o `pokemon: null` para rechazarla) | `{aventura}` |
| `POST /api/aventura/primero` | `{jugador, indice}` | `{aventura}` |
| `POST /api/aventura/abandonar` | `{jugador}` | `{aventura}` como estaba antes del combate |

El servidor solo escucha en `127.0.0.1`, así que nadie de tu red puede conectarse. Desde CLion, el historial se guarda en `partidas.json` y las aventuras en `aventuras.json`, en la carpeta del proyecto.

## Créditos

- Datos y sprites: [PokeAPI](https://pokeapi.co) y su repositorio de sprites.
- [cpp-httplib](https://github.com/yhirose/cpp-httplib) y [nlohmann/json](https://github.com/nlohmann/json), licencia MIT.
- Tipografías Bricolage Grotesque y Atkinson Hyperlegible (Google Fonts, licencia OFL).
- Los gritos se cargan desde la PokeAPI. Los efectos de sonido se generan en el navegador y sus melodías son propias de este proyecto.
- Los líderes de la aventura son personajes originales, y los íconos de tipo se dibujaron para este proyecto.

Pokémon y sus nombres son marcas de Nintendo, Game Freak y The Pokémon Company. Este es un proyecto personal sin fines comerciales.
