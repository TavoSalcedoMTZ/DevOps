# README

# ARCADE RESCUE — arcade-rescue-starter

> **Estado del proyecto: heredado.** El estudio anterior lo dejó a medias.
Compila “a veces”, nadie sabe qué versión está publicada y no existe pipeline.
> 

 Snake en C++17 con raylib. Este repositorio es el punto de partida de la
actividad **ARCADE RESCUE: de build roto a release**. El objetivo no es reescribir
el juego: es **rescatarlo** y convertirlo en un producto que se compile, se pruebe,
se empaquete y se distribuya de forma automática.

Lee el documento de la actividad que te entregará el instructor antes de tocar
código: ahí están el cronograma, los entregables y la rúbrica.

---

## 1. Qué hay en el repositorio

```
.
├── CMakeLists.txt        # build del proyecto
├── VERSION               # version del producto
├── Dockerfile            # imagen de contenedor (heredada)
├── assets/               # fuente pixel y icono
├── include/arcade/       # cabeceras del nucleo y del frontend
├── src/                  # logica del juego + frontends
├── docs/                 # investigacion.md
├── .github/workflows     # actions con las pruebas
└── tests/                # arnes de pruebas y un par de pruebas iniciales
```

- `include/arcade/game.hpp` y `src/game.cpp`: reglas del juego (sin gráficos).
- `src/frontend_raylib.cpp`: ventana, input y dibujo con raylib.
- `src/frontend_console.cpp`: versión de terminal.
- `src/app.cpp`: bucle de simulación, clock de ticks y modo `--headless`.
- `src/main.cpp`: argumentos de línea de comandos.

El binario soporta `--headless`, que simula partidas sin abrir ventana. Sirve para
CI y para contenedores sin GPU.

## 2. Cómo empezar

Requisitos: CMake ≥ 3.20, compilador con C++17, Git. raylib se descarga sola
durante la configuración (necesita conexión la primera vez).

```bash
# (comando heredado del README anterior)
g++ -std=c++17 -O2 src/main.cpp -o arcade_rescue
./arcade_rescue
```

Si ese comando no funciona, revisa cómo está definido el build en `CMakeLists.txt`.
El proyecto está pensado para compilarse con CMake:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

En Windows con Visual Studio:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Ejecución:

```bash
./build/arcade_rescue            # ventana (raylib)
./build/arcade_rescue --console  # terminal
./build/arcade_rescue --headless --ticks 300 --seed 7
```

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

El workflow `.github/workflows/docker.yml` construye la imagen, ejecuta el smoke test y la publica en GitHub Container Registry con el `GITHUB_TOKEN` del repositorio (sin tokens guardados en el repo). En los PR solo construye y prueba; publica al llegar a `main` y al subir un tag `v*.*.*`.

```bash
docker pull ghcr.io/tavosalcedomtz/arcade-rescue:v1.0.0
docker run --rm ghcr.io/tavosalcedomtz/arcade-rescue:v1.0.0
```

## Uso de IA

Se usó Claude (Anthropic) como apoyo en la parte de Docker y GHCR:

- Lectura del Dockerfile heredado y detección de sus problemas.
- Borrador del `Dockerfile` multi-etapa, el `.dockerignore` y el workflow `docker.yml`.
- Diagnóstico del error de integración de Docker con WSL.
- Redacción de este documento.

## 4. Pruebas

Hay un arnés mínimo sin dependencias externas en `tests/` con dos pruebas de
humo. **No está enganchado al build**: `ctest` no ejecuta nada todavía.

El equipo debe:

1. Enganchar la carpeta de pruebas al build.
2. Escribir al menos **tres pruebas automatizadas** propias.
3. Conseguir que al menos una de ellas **falle con el código heredado** y pase
tras la corrección.

### Testing (Github Actions)

Actualmente tenemos un pipeline el cual ejecuta 3 pruebas de comprobacion.

### ci.yml

> Este workflow tiene 4 jobs principales
> 
> - **Lint**: verificar que funcione con el ubuntu, comprobar el formato del codigo utilizando el clang por lo que se tiene que instalar y comprobar
> - **BuildTest:** Ejecuta una buildtest y instalar dependencias(raylib), configuramos y copilamos todo para la smoketest headless
> - **Empaquetar**: adjuntamos todos los archivos binarios y assets
> - **Subir Artifacts**: subimos los paquetes compromidos de ambos sistemas operativos

### docker.yml

> 
> 
> 
> Este workflow tiene **1 job** principal llamado docker, que se ejecuta en Ubuntu y se encarga de construir, probar y publicar la imagen Docker en GitHub Container Registry (GHCR).
> 
> - **Configurar nombre de imagen:** Convierte el nombre del propietario del repositorio a minúsculas para cumplir con los requisitos de GHCR.
> - **Configurar Buildx:** Prepara Docker Buildx para permitir la construcción de imágenes y aprovechar la caché de compilación.
> - **Generar metadatos:** Utiliza Docker Metadata Action para generar automáticamente las etiquetas de la imagen según la versión semántica, rama o commit.
> - **Build local:** Construye la imagen Docker localmente sin publicarla, asignándole la etiqueta smoke y aplicando los metadatos correspondientes.
> - **Smoke Test:** Ejecuta un contenedor de prueba para comprobar que la imagen Docker se construye y funciona correctamente.
> - **Login a GHCR:** Inicia sesión en GitHub Container Registry utilizando el token de GitHub. Este paso se omite en los eventos de Pull Request.
> - **Publicar imagen:** Sube la imagen Docker a GHCR con todas las etiquetas generadas. También se omite durante los Pull Requests.

### release.yml

> Este workflow tiene **1 job** principal llamado binaries , que se ejecuta en dos sistemas operativos mediante una matriz de compilación.
> 
> - **Verificar versión:** Comprueba que el contenido del archivo VERSION coincida con la versión del tag de GitHub Release.
> - **Dependencias:** Instala las dependencias de sistema necesarias para utilizar Raylib en Linux.
> - **Configurar, compilar y probar:** Utiliza CMake para configurar el proyecto, compilarlo en modo Release y ejecutar las pruebas automatizadas mediante CTest.
> - **Empaquetar:** Genera un archivo .zip independiente para cada sistema operativo, incluyendo los archivos instalables del proyecto mediante cmake —install
> - **Adjuntar a la Release:** Sube los paquetes .zip generados a la GitHub Release correspondiente al tag publicado, utilizando GitHub CLI.

Con una de estas pruebas pudimos comprobar un error heredado 

[https://github.com/TavoSalcedoMTZ/DevOps/actions/runs/46827948218/job/143277603272](https://github.com/TavoSalcedoMTZ/DevOps/actions/runs/46827948218/job/143277603272)

Que era ocasionando por el clang que detectaba que teniamos el formato de los codigos incorrectos asi que ejecutando correciones de formato, pudimos subirlo y pasar la pruebaS

![image.png](image.png)

## 5. Informe de QA (heredado)

Estos son los síntomas que reportaron los jugadores antes de que el estudio
cerrara. No hay reproducción paso a paso ni stack traces: ese trabajo es tuyo.

- “En una máquina limpia el build no termina.”
- “A veces la comida aparece donde ya está la serpiente.”
- “El marcador no cuadra con las comidas que llevo.”
- “La partida no termina cuando debería.”
- “Al ejecutar desde la carpeta de build, la fuente pixel no carga.”
- “`ctest` dice que no hay pruebas.”

## 6. Reglas de la actividad

- No cambies las reglas del juego para que las pruebas pasen: corrige la causa.
- Los workflows de GitHub Actions se construyen **desde cero**; no se entregan.
- No subas secretos, tokens ni credenciales al repositorio.
- No subas artefactos de build (`build/`, binarios, ZIPs).
- Cada corrección debe tener un commit con un mensaje que explique el *porqué*.

## 7. Entregables (resumen)

Repositorio propio en GitHub con: juego funcional, lint y pruebas, workflows de
CI con matrix Linux/Windows, artifacts descargables, release tagueada, imagen en
GHCR, página en GitHub Pages y un documento de investigación sobre una
herramienta que no se haya visto en clase.

La rúbrica completa y el detalle de cada entregable están en el documento de la
actividad.

---

Licencia MIT. Fuente *Press Start 2P* bajo SIL Open Font License 1.1
(`assets/fonts/OFL.txt`).