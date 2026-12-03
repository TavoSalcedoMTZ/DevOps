# ARCADE RESCUE

Snake en C++17 con raylib. Lo heredamos a medias: compilaba "a veces", no tenía
pruebas enganchadas, nadie sabía qué versión estaba publicada y no había pipeline.
Lo rescatamos sin reescribir el juego: ahora se compila, se prueba, se empaqueta y
se distribuye de forma automática con GitHub Actions.

| Entregable | Dónde |
|---|---|
| Página del proyecto (GitHub Pages) | https://tavosalcedomtz.github.io/DevOps/ |
| Release v1.0.0 (binarios Linux y Windows) | https://github.com/TavoSalcedoMTZ/DevOps/releases/tag/v1.0.0 |
| Imagen de contenedor (GHCR) | `ghcr.io/tavosalcedomtz/arcade-rescue` — [paquete](https://github.com/TavoSalcedoMTZ/DevOps/pkgs/container/arcade-rescue) |
| Pipelines | [Actions](https://github.com/TavoSalcedoMTZ/DevOps/actions) |
| Investigación (Dependabot) | [docs/investigacion.md](docs/investigacion.md) |

**Equipo**

- **Octavio Salcedo**: GitHub (workflows de CI/CD, releases, GHCR y Pages).
- **Ramses López**: juego en C++ (build con CMake, corrección de bugs y pruebas).
- **Alex Ortiz**: Docker (Dockerfile multi-etapa e imagen del contenedor).

---

## 1. Qué hay en el repositorio

```
.
├── CMakeLists.txt        # build del proyecto (CMake ≥ 3.20, C++17)
├── VERSION               # versión del producto (1.0.0)
├── Dockerfile            # imagen headless multi-etapa
├── assets/               # fuente pixel y icono
├── include/arcade/       # cabeceras del núcleo y del frontend
├── src/                  # lógica del juego + frontends
├── tests/                # arnés de pruebas registrado en CTest
├── docs/                 # sitio de GitHub Pages e investigación
└── .github/
    ├── workflows/        # ci.yml, docker.yml, release.yml
    └── dependabot.yml    # actualizaciones de acciones y de la imagen base
```

- `include/arcade/game.h` y `src/game.cpp`: reglas del juego (sin gráficos).
- `src/frontend_raylib.cpp`: ventana, input y dibujo con raylib.
- `src/frontend_console.cpp`: versión de terminal.
- `src/app.cpp`: bucle de simulación, clock de ticks y modo `--headless`.
- `src/main.cpp`: argumentos de línea de comandos.

El binario soporta `--headless`, que simula partidas sin abrir ventana. Lo usamos
en CI y en el contenedor, que no tienen pantalla ni GPU.

## 2. Cómo compilar y jugar

Requisitos: CMake ≥ 3.20, compilador con C++17 y Git. raylib se descarga sola
durante la configuración (necesita conexión la primera vez).

Linux:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/arcade_rescue
```

Windows con Visual Studio:

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\arcade_rescue.exe
```

Otros modos:

```bash
./build/arcade_rescue --console                         # terminal
./build/arcade_rescue --headless --ticks 300 --seed 7   # simulación sin ventana
```

Si no quieres compilar, descarga el `.zip` de tu sistema desde el
[release](https://github.com/TavoSalcedoMTZ/DevOps/releases/latest).

Controles: **WASD**/flechas, **ESPACIO** iniciar, **P** pausa, **R** reiniciar,
**ESC** salir. Reglas: +10 puntos por comida, una celda de crecimiento por comida,
victoria al alcanzar la meta de comidas, derrota al chocar con el borde o con el
propio cuerpo.

## 3. Docker

La imagen es **headless**: compila el juego, ejecuta las pruebas y corre un smoke test sin entorno gráfico. La interfaz gráfica (raylib) no va en el contenedor porque este no tiene pantalla ni GPU; por eso se compila con `-DARCADE_RESCUE_WITH_RAYLIB=OFF` y el smoke test usa `--headless`.

### Qué hace el Dockerfile

Es multi-etapa:

- **`build`**: parte de `ubuntu:24.04`, instala `build-essential` y `cmake`, compila con CMake sin raylib, ejecuta `ctest` e instala en `/opt/arcade-rescue`. Si una prueba falla, la imagen no se construye.
- **`runtime`**: copia solo el binario y los assets. Corre como el usuario `ubuntu`, sin privilegios.

`CMD` ejecuta `arcade_rescue --headless --ticks 300 --seed 7`. El código de salida del contenedor es el del juego: **0** si todas las invariantes se cumplieron y distinto de 0 si no (por ejemplo, `INVARIANT VIOLATION` sale con 2).

El `.dockerignore` deja fuera `.git`, `.vs`, `build/` y `dist/` para mantener el contexto de build mínimo. Además, el Dockerfile copia solo las carpetas que necesita para compilar.

### Qué se corrigió respecto al Dockerfile heredado

- `apt-get install` sin `-y`: el build quedaba esperando confirmación y no terminaba.
- Usaba `ubuntu:latest`, que no es reproducible.
- Compilaba solo `main.cpp` con `g++`, ignorando CMake, `include/` y el núcleo del juego.
- Copiaba todo el repo, incluido `.git` y `.vs`.
- Ejecutaba el juego con GUI, algo imposible dentro de un contenedor.
- `CMakeLists.txt` pedía C++14, pero el código usa `std::filesystem` y `std::clamp` (C++17).

### Construir y probar en local

```bash
docker build -t arcade-rescue:local --build-arg VERSION=1.0.0 .
docker run --rm arcade-rescue:local
```

Salida esperada: una línea JSON con `"event":"headless"` y código de salida 0.

### Descargar la imagen publicada (GHCR)

```bash
docker pull ghcr.io/tavosalcedomtz/arcade-rescue:v1.0.0
docker run --rm ghcr.io/tavosalcedomtz/arcade-rescue:v1.0.0
```

## 4. Pruebas

El arnés de `tests/` (sin dependencias externas) está registrado en CTest con
`include(CTest)` + `add_subdirectory(tests)` en `CMakeLists.txt`, así que corre en
cada build del CI y dentro del Dockerfile.

```bash
ctest --test-dir build --output-on-failure            # Linux
ctest --test-dir build -C Release --output-on-failure # Windows
```

Pruebas actuales:

| Prueba | Qué comprueba |
|---|---|
| `default_config_is_valid` | La configuración por defecto es válida (tablero 24×18). |
| `game_starts_in_ready_state` | Una partida nueva empieza en `Ready` y arranca con `start()`. |

### Pruebas de reglas (`tests/test_rules.cpp`)

Cada prueba reproduce uno de los síntomas del informe de QA (sección 6). Para
demostrar que de verdad detectan los bugs, corrimos el mismo arnés dos veces:

- **Antes**: `src/game.cpp` y `src/assets.cpp` del commit `528057e`, sin las correcciones.
- **Después**: el código actual de `main`, con las correcciones.

| Prueba | Qué bug reproduce | Antes | Después |
|---|---|---|---|
| `eating_food_adds_exactly_points_per_food` | El marcador no cuadra: la primera comida daba 40 puntos en vez de 10. | Falla | Pasa |
| `reaching_food_to_win_ends_in_victory` | La partida no termina al llegar a `foodToWin`. | Falla | Pasa |
| `food_never_spawns_on_the_snake` | La comida aparece sobre la serpiente (50 partidas con semillas distintas). | Falla | Pasa |
| `leaving_the_board_ends_the_game` | La serpiente avanzaba una celda fuera del tablero antes de perder. | Falla | Pasa |
| `reversing_direction_is_ignored` | Un giro de 180° hacía que la serpiente se mordiera el cuello. | Falla | Pasa |
| `hitting_own_body_near_the_tail_is_game_over` | La cabeza podía atravesar la penúltima celda del cuerpo. | Falla | Pasa |
| `assets_are_found_outside_the_source_folder` | La fuente y el icono no cargaban desde la carpeta de build. | Falla | Pasa |

Resultado del arnés en cada caso:

```
Antes:   Resultado: 2/9 pruebas correctas, 9 comprobaciones fallidas
Después: Resultado: 9/9 pruebas correctas
```

Las 2 pruebas que pasan en ambos casos son las de humo originales, que no
dependen de los bugs. Para la prueba de assets, CTest define la variable
`ARCADE_RESCUE_ASSETS` y la ejecuta desde `build/tests`, donde no existe
`./assets`: así se comprueba el mismo caso que reportó QA.

Para repetir el "antes" en local sin tocar la copia de trabajo:

```powershell
git worktree add ..\DevOps-antes HEAD
cd ..\DevOps-antes
git checkout 528057e -- src/game.cpp src/assets.cpp
cmake -S . -B build -DARCADE_RESCUE_WITH_RAYLIB=OFF
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cd ..\DevOps
git worktree remove ..\DevOps-antes --force
```

## 5. CI/CD con GitHub Actions

Los tres workflows se escribieron desde cero. Ninguno usa tokens guardados en el
repo: la publicación en GHCR y en el release usa el `GITHUB_TOKEN` que GitHub da a
cada run.

### `ci.yml` 

Tiene **2 jobs**:

- **`lint`**: instala `clang-format` 22.1.3 (la misma versión que usamos en local) y
  verifica que todo `src/`, `include/` y `tests/` respete `.clang-format`. Si un
  archivo no tiene el formato correcto, el job falla.
- **`build-test`**: corre en una matriz **ubuntu-latest / windows-latest**. En cada
  sistema:
  1. Instala las librerías de sistema que raylib necesita (solo Linux).
  2. Configura y compila con CMake en Release (raylib se descarga con `FetchContent`).
  3. Ejecuta las pruebas con `ctest`.
  4. Hace un smoke test: `arcade_rescue --headless --ticks 300 --seed 7`.
  5. Empaqueta binario + assets con `cmake --install` y los sube como artifact
     descargable (`arcade-rescue-Linux` y `arcade-rescue-Windows`).

El lint ya nos frenó una vez: el código heredado no respetaba el formato y el
[run del lint](https://github.com/TavoSalcedoMTZ/DevOps/actions/runs/46827948218/job/143277603272)
falló en 4 archivos. Se corrigió con `clang-format -i` en el commit `dd16778`.

https://github.com/TavoSalcedoMTZ/DevOps/actions/runs/46827948218/job/143277603272


### `docker.yml` 

Tiene **1 job** que construye, prueba y publica la imagen en GHCR:

- **Nombre de imagen**: convierte el dueño del repo a minúsculas (GHCR lo exige).
- **Buildx y metadatos**: genera etiquetas automáticas según el tag semántico
  (`v1.0.0`, `1.0.0`, `1.0`), la rama y el commit.
- **Build local y smoke test**: construye la imagen y ejecuta un contenedor de prueba.
- **Login y publicación en GHCR**: solo fuera de los PR. En un PR la imagen se
  construye y se prueba, pero no se publica.

### `release.yml`

Tiene **1 job** (`binaries`) en matriz Linux/Windows:

- **Verifica la versión**: el archivo `VERSION` debe coincidir con el tag del release.
- **Compila y prueba** en Release con CMake y CTest.
- **Empaqueta** un `.zip` por sistema con `cmake --install`.
- **Adjunta los zips** al release con GitHub CLI.

### Versionado y releases

Usamos versionado semántico. El release `v1.0.0` es un tag anotado sobre `main`;
al publicarlo, `release.yml` adjuntó los binarios y `docker.yml` publicó la imagen
con las etiquetas `v1.0.0`, `1.0.0`, `1.0` y `latest`.

## 6. QA

Estos son los síntomas que reportaron los jugadores del proyecto heredado y el
commit que corrige cada uno:

| Síntoma reportado | Causa y corrección |
|---|---|
| "En una máquina limpia el build no termina." | El Dockerfile hacía `apt-get install` sin `-y` y compilaba solo `main.cpp`. Se reemplazó por una imagen multi-etapa con CMake ([`dfdfee2`](https://github.com/TavoSalcedoMTZ/DevOps/commit/dfdfee2)). |
| "A veces la comida aparece donde ya está la serpiente." | `spawnFood` no revisaba el cuerpo ([`1a13a08`](https://github.com/TavoSalcedoMTZ/DevOps/commit/1a13a08)). |
| "El marcador no cuadra con las comidas que llevo." | El puntaje ahora suma `pointsPerFood` por comida ([`507199c`](https://github.com/TavoSalcedoMTZ/DevOps/commit/507199c)). |
| "La partida no termina cuando debería." | La victoria usaba 50 fijo en vez de `config.foodToWin` ([`06d1d3d`](https://github.com/TavoSalcedoMTZ/DevOps/commit/06d1d3d)). También se corrigieron el choque con el propio cuerpo al crecer ([`f01fb02`](https://github.com/TavoSalcedoMTZ/DevOps/commit/f01fb02)), el borde del tablero ([`7f1a6cc`](https://github.com/TavoSalcedoMTZ/DevOps/commit/7f1a6cc)) y los giros de 180° ([`c66700c`](https://github.com/TavoSalcedoMTZ/DevOps/commit/c66700c)). |
| "Al ejecutar desde la carpeta de build, la fuente pixel no carga." | `findAsset` ahora sigue el orden de búsqueda documentado ([`5d27353`](https://github.com/TavoSalcedoMTZ/DevOps/commit/5d27353)). |
| "`ctest` dice que no hay pruebas." | La carpeta `tests/` no estaba en el build; se registró en CTest ([`abba53e`](https://github.com/TavoSalcedoMTZ/DevOps/commit/abba53e)) y se corrigió su include ([`10c5dac`](https://github.com/TavoSalcedoMTZ/DevOps/commit/10c5dac)). |

## 7. Uso de IA

Usamos Claude (Anthropic) como apoyo. Todo lo que generó lo revisamos, lo
probamos en local o en el CI y lo subimos con nuestros propios commits.

- **Docker y GHCR**: lectura del Dockerfile heredado y detección de sus problemas;
  borrador del `Dockerfile` multi-etapa, el `.dockerignore` y `docker.yml`;
  diagnóstico del error de integración de Docker con WSL.
- **GitHub**: guía para organizar ramas, PRs y protección de `main`; correcion en redaccion de
  `ci.yml` y `release.yml` y investigacion de estos; revisión de los links de la página de Pages.
- **Organizacion**: Apoyo para organizacion y division de tareas y objetivos.
- **Documentación**: apoyo en la redacción de este README.

---

Licencia MIT. Fuente *Press Start 2P* bajo SIL Open Font License 1.1
(`assets/fonts/OFL.txt`).
