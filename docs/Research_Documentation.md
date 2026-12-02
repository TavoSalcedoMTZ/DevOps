# Investigación: Dependabot

## 1. ¿Qué es y qué problema resuelve?

Dependabot es una herramienta integrada en GitHub que revisa de forma periódica las dependencias de un repositorio y, cuando encuentra una versión más nueva, abre automáticamente un *pull request* con la actualización.

En nuestro proyecto resuelve un problema concreto: el pipeline depende de **acciones de GitHub** (`actions/checkout`, `actions/upload-artifact`, etc.) y de una **imagen base de Docker**. Esas versiones envejecen sin que nadie se dé cuenta, y con el tiempo dejan de recibir parches de seguridad o se vuelven obsoletas. El proyecto que heredamos es justo el ejemplo de lo que pasa cuando nadie le da mantenimiento: dependencias sin control y nadie que sepa qué versión es la buena.

Con Dependabot, cada actualización llega como un PR que pasa por el mismo CI que el resto del código. Si el build o las pruebas fallan, no se fusiona.

## 2. ¿Por qué la elegimos frente a otras alternativas?

| Alternativa: Por qué no la elegimos |
| Actualizar a mano: Depende de que alguien se acuerde; es lo que falló en el proyecto heredado. |
| Renovate: Es más configurable, pero requiere instalar una GitHub App externa y su configuración es más compleja para un equipo con poco tiempo. |
| No actualizar: Deja vulnerabilidades sin corregir y hace que cada actualización futura sea más grande y riesgosa. |

Elegimos Dependabot porque **ya viene integrado en GitHub** (no hay que instalar nada), se configura con **un solo archivo YAML** y se conecta directamente con el CI que ya construimos: cada PR de Dependabot se valida con los mismos checks.

## 3. ¿Cómo se integra en nuestro pipeline o repositorio?

- La configuración vive en `.github/dependabot.yml`, en la rama `main`.
- Dependabot revisa dos ecosistemas:
  - **`github-actions`**: las acciones usadas en los workflows de `.github/workflows/`.
  - **`docker`**: la imagen base declarada en el `Dockerfile`.
- Una vez por semana busca versiones nuevas. Si encuentra una, abre un PR con el prefijo `chore(deps)`.
- Ese PR dispara el workflow de CI (lint, build en Linux y Windows, pruebas). Un integrante del equipo revisa los cambios y, si todo está en verde, lo fusiona.

## 4. ¿Qué configuración mínima necesitó?

Un solo archivo, `.github/dependabot.yml`:

```yaml
version: 2
updates:
  - package-ecosystem: "github-actions"
    directory: "/"
    schedule:
      interval: "weekly"
    open-pull-requests-limit: 5
    commit-message:
      prefix: "chore(deps)"

  - package-ecosystem: "docker"
    directory: "/"
    schedule:
      interval: "weekly"
    open-pull-requests-limit: 2
    commit-message:
      prefix: "chore(deps)"
```

No requiere tokens, secretos ni servicios externos. Para forzar una revisión sin esperar a la semana siguiente se usa **Insights → Dependency graph → Dependabot → Check for updates**.

## 5. ¿Qué evidencia demuestra que funciona? (URL, run, captura)

- Archivo de configuración versionado: `<enlace a .github/dependabot.yml en main>`
- Pull request abierto por Dependabot: `<enlace al PR>`
- Run de CI en verde sobre ese PR: `<enlace al run>`
- PR revisado y fusionado: `<enlace al commit del merge>`
- Captura de la pestaña Dependabot en *Insights → Dependency graph*: `<captura>`

## 6. ¿Qué limitaciones, costos o riesgos tiene?

- **No ve las dependencias de CMake.** raylib se descarga con `FetchContent` en `CMakeLists.txt`, y Dependabot no soporta ese mecanismo. Esa dependencia se sigue actualizando a mano.
- **Las etiquetas genéricas no se actualizan.** Si el `Dockerfile` usa `ubuntu:latest`, Dependabot no propone cambios porque no hay una versión fija que comparar. Para aprovecharlo, la imagen base debe estar fijada a una versión concreta, por ejemplo `ubuntu:24.04`.
- **Solo lee la rama por defecto.** El archivo no tiene efecto mientras esté únicamente en una rama de trabajo.
- **Puede generar ruido.** Muchos PRs pequeños si hay muchas dependencias; por eso limitamos los PRs abiertos y usamos frecuencia semanal.
- **Un PR verde no garantiza que todo esté bien.** Solo prueba lo que cubren nuestras pruebas; una actualización mayor puede requerir revisión humana aunque el CI pase.
- **Costo:** gratuito en repositorios de GitHub. Cada PR consume minutos de GitHub Actions al correr el CI.

## 7. ¿Qué aprendimos y qué haríamos distinto?

- Aprendimos que mantener un proyecto no es solo corregir bugs: las dependencias también envejecen, y automatizar su revisión evita que el repositorio vuelva al estado en que lo heredamos.
- Aprendimos que Dependabot solo funciona desde `main`, lo que nos obligó a entender mejor la diferencia entre la rama de trabajo y la rama por defecto.
- Nos dimos cuenta de que el valor real de Dependabot depende del CI: sin pruebas automatizadas, un PR de actualización solo se podría aceptar "a ciegas".
- Si lo volviéramos a hacer, fijaríamos desde el inicio la versión de la imagen base de Docker y buscaríamos una forma de controlar también la versión de raylib, que hoy queda fuera de Dependabot.
