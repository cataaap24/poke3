# Poke3

Juego de batallas Pokémon por turnos. La lógica está hecha en **C++17 con programación orientada a objetos** y la interfaz es una página web que se abre en el navegador. Los Pokémon, sus estadísticas, movimientos y sprites vienen de la [PokeAPI](https://pokeapi.co).

- **Modo aventura**: escoges un inicial y vences a 8 líderes; tus Pokémon ganan experiencia, suben de nivel, aprenden movimientos y evolucionan. El progreso se guarda.
- Contra la CPU (fácil, normal o difícil) o dos jugadores en el mismo computador. En dos jugadores el campo gira para que cada quien vea a su Pokémon de espaldas.
- Equipos de 1 a 6 Pokémon reales (los 1025), con sus movimientos en español.
- Tabla de tipos completa, STAB, golpes críticos, precisión, prioridad y velocidad.
- Estados alterados: quemadura, parálisis, veneno, sueño y congelación.
- Mochila con Superpoción, Hiperpoción, Revivir y Cura Total.
- Cambio de Pokémon, Forcejeo sin PP, rendición e historial de partidas.
- Gritos reales de cada Pokémon y efectos de sonido (con botón para silenciar), y Pokémon variocolor con probabilidad de 1 en 64.

El proyecto empezó como un juego de consola. Esa versión, con sus errores corregidos, sigue en `version-consola/`.

## Cómo jugar (CLion en Windows)

1. Abre la carpeta del proyecto en CLion (**File > Open** y escoge la carpeta `poke3`).
2. CLion detecta el `CMakeLists.txt` solo. Si pregunta por el toolchain, usa el **MinGW** que trae CLion.
3. Arriba a la derecha, en la lista de configuraciones, escoge **poke3** y dale a **Run** (el triángulo verde).
4. Se abre el navegador en `http://localhost:8080`. Si no se abre solo, copia esa dirección.
5. Para apagar el juego, detén el programa en CLion (cuadrado rojo).

Necesitas internet mientras juegas: la página descarga los Pokémon de la PokeAPI. Lo que ya descargaste queda guardado en el navegador y la segunda vez carga más rápido.

Opciones del ejecutable (en CLion: **Edit Configurations > Program arguments**):

| Opción | Para qué sirve |
| --- | --- |
| `--puerto 9000` | Empezar en otro puerto. Si está ocupado, el juego prueba con los 9 siguientes (igual que con el 8080) |
| `--sin-navegador` | No abrir el navegador automáticamente |

### Sin CLion (terminal)

```bash
cmake -S . -B build
cmake --build build
./build/poke3            # en Windows: build\poke3.exe
```

### Pruebas del motor

Escoge la configuración **pruebas_motor** y dale a Run, o en la terminal:

```bash
./build/pruebas_motor
```

Debe terminar con `950 comprobaciones correctas, 0 fallidas`. Simulan cientos de batallas completas contra las tres dificultades y aventuras enteras, y revisan la tabla de tipos, las estadísticas, el daño, los objetos, la experiencia, la evolución y las reglas.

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
- El progreso se guarda en `aventuras.json` entre combates. Si cierras el juego en pleno combate, al volver estás como antes de ese combate.

## Cómo está organizado

```
poke3/
  src/motor/        La lógica del juego. No sabe nada de pantallas ni de internet.
  src/servidor/     Servidor HTTP local: recibe las jugadas del navegador y le responde.
  web/              La interfaz (HTML, CSS y JavaScript sin frameworks).
  pruebas/          Pruebas del motor.
  version-consola/  El juego original de consola, corregido.
  externo/          cpp-httplib y nlohmann/json (bibliotecas de un solo archivo, licencia MIT).
```

El navegador busca los Pokémon en la PokeAPI y se los manda al servidor. El servidor arma los objetos del motor (`Pokemon`, `Equipo`, `Entrenador`, `Batalla`) y desde ahí **todas las reglas las decide C++**: quién ataca primero, cuánto daño hace, si falla, si quema, qué hace la CPU. La página solo muestra los eventos que devuelve el servidor.

¿Por qué la PokeAPI se llama desde el navegador y no desde C++? Porque la PokeAPI usa HTTPS, y en C++ con MinGW eso exige compilar e instalar OpenSSL en Windows. Desde el navegador funciona sin instalar nada.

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
| **Excepciones propias** | `Excepciones.h`: `ErrorJuego` y sus hijas (`ErrorDatosInvalidos`, `ErrorAccionInvalida`, `ErrorEstadoBatalla`, `ErrorNoEncontrado`). Cada una sabe su código HTTP, así que el servidor las atrapa todas con un solo `catch`. |
| **friend** | `Batalla` declara amigas a las tres acciones: son las únicas que pueden modificarla por dentro. La IA solo recibe `const Batalla&` y no puede tocar nada. `Pokemon` usa `friend` para sobrecargar `operator<<`. |
| **Sobrecarga** | `operator<<` para imprimir un `Pokemon`; `efectividad()` acepta un tipo o una lista de tipos. |
| **Memoria con punteros inteligentes** | `std::unique_ptr` en todo el motor: no hay ni un `delete` manual. Las clases que no tiene sentido copiar (`Pokemon`, `Batalla`) prohíben la copia con `= delete`. |
| **Patrones de diseño** | Estado (`EstadoAlterado`), Estrategia (`EstrategiaIA`), Comando (`Accion`) y Fábrica (`EstadoAlterado::crear`, `EstrategiaIA::crear`). |
| **Constructor delegado y clases de utilidad** | `Aventura` tiene dos constructores y el de aventura nueva delega en el de aventura cargada, así la validación vive en un solo lugar. `Experiencia` y `CalculadoraDanio` solo tienen métodos `static`. |

En la versión original cada tipo era una subclase (`PokemonFuego`, `PokemonAgua`). Con 18 tipos y Pokémon de dos tipos a la vez harían falta cientos de clases, y el tipo no cambia el comportamiento, solo un número en una tabla. Por eso ahora el tipo es un dato y la herencia se usa donde sí hay comportamiento distinto.

## Reglas del combate

- Todos los Pokémon pelean a **nivel 50** con estadísticas calculadas con la fórmula oficial (IV 31, EV 0), para que la pelea sea pareja.
- Daño: `((2 × Nivel / 5 + 2) × Poder × Ataque / Defensa) / 50 + 2`, multiplicado por un factor aleatorio (0,85 a 1), STAB (×1,5), efectividad de tipos, crítico (×1,5) y quemadura (×0,5 en ataques físicos).
- Orden del turno: cambiar de Pokémon y usar objetos van primero; luego los movimientos con prioridad (como Ataque Rápido); a igual prioridad, el más veloz. La parálisis reduce la velocidad a la mitad.
- Se excluyen los movimientos con reglas que el motor no simula todavía (Hiperrayo, Rayo Solar, Explosión, Enfado, Golpe Bajo y similares), porque sin esas reglas quedarían demasiado fuertes.

## API del servidor

Todas las respuestas son JSON. Los errores vienen como `{"error": "mensaje", "categoria": "..."}`.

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

El servidor solo escucha en `127.0.0.1`, así que nadie de tu red puede conectarse. El historial se guarda en `partidas.json` y las aventuras en `aventuras.json`, en la carpeta del proyecto.

## Créditos

- Datos y sprites: [PokeAPI](https://pokeapi.co) y su repositorio de sprites.
- [cpp-httplib](https://github.com/yhirose/cpp-httplib) y [nlohmann/json](https://github.com/nlohmann/json), licencia MIT.
- Tipografías Bricolage Grotesque y Atkinson Hyperlegible (Google Fonts, licencia OFL).
- Los gritos se cargan desde la PokeAPI. Los efectos de sonido se generan en el navegador y sus melodías son propias de este proyecto.
- Los líderes de la aventura son personajes originales.

Pokémon y sus nombres son marcas de Nintendo, Game Freak y The Pokémon Company. Este es un proyecto personal sin fines comerciales.
