# AGENTS.md

## What this is

C++20 Conway's Game of Life on a FIXED 1e6×1e6 board: terminal menu + GLFW/OpenGL
window + Qt6 control panel. Binary `conway`.

- **La documentación canónica es `README.md`** (reglas, límites, arquitectura,
  decisiones de diseño y su rationale). Este fichero solo añade lo operativo
  para agentes. No dupliques conocimiento: si añades rationale, va al README.
- **El código NO lleva comentarios de documentación ni narrativa** — el
  borrado fue deliberado: NO los re-aadas al tocar ficheros. Se toleran solo
  marcadores estructurales: `} // namespace x`, hints de argumento (`/*size=*/`)
  y banners de separador (`// --- x ---`).
- **Idioma:** README, strings de UI (menú, panel, título de ventana) y los
  mensajes del chat con el usuario van **en español**.

## Commands

```sh
cmake -S . -B build && cmake --build build -j        # Release es el build type por defecto
ctest --test-dir build --output-on-failure           # 6 suites: grid, gridlod, camera, menu_input, population, life
ctest --test-dir build -R life -V                    # suite suelta
cmake --build build-san -j && ctest --test-dir build-san --output-on-failure   # ASan+UBSan
./build/conway                                       # requiere sesión X11/Wayland
```

- `build-san/` = Debug con `-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined
  -fno-omit-frame-pointer -g"`. Hecho = ambos árboles compilan limpio y pasan
  `ctest`.
- CMake *configure* exige siempre glfw3/glew/gl (pkg-config) y `qt6-base-dev`
  aunque solo vayas a testear: el target `conway` también se configura.
- No hay lint/format ni CI.

## Build gotchas

- `-Wall -Wextra -Wpedantic -Werror` global: un warning rompe el build.
- GCC 13+ / Clang 16+ (`std::format`, `std::source_location`).
- Sin framework de tests: cada `tests/test_*.cpp` es un exe standalone con su
  `check()` (deduplica asserts por `source_location`, ver README/Tests).
  Registra suites nuevas en `tests/CMakeLists.txt` vía `add_test`; el nombre
  del test puede diferir del fichero (`menu_input` ↔ `test_menuinput.cpp`).
- `<GL/glew.h>` antes de cualquier `gl.h` (GLFW arrastra `gl.h` en X11):
  `main.cpp` y `Application.cpp` dependen de ese orden.

## Boundaries (convención, no herramienta)

- `conway_core` = `src/scene/` + `src/cli/` + `src/life/`: lógica pura, jamás
  `<GL/glew.h>`, GLFW ni Qt (eso mantiene las 6 suites headless). OpenGL vive
  en `src/render/` (+ `Application.cpp`); Qt en `src/ui/` (+ `main.cpp`).
- Includes relativos a `src/`: `#include "life/GameOfLife.h"`.
- Shaders embebidos como raw strings en `src/render/BuiltinShaders.h` (no hay
  `.glsl` en disco).
- Hilos (contrato, detalle en README/Arquitectura): Qt = hilo principal;
  GLFW/GL/motor = worker. Único canal = `app::SimControls` (solo atomics;
  demandas del panel, estadísticas publicadas por el worker). Tras escribir una
  demanda, `glfwPostEmptyEvent()`. `setQuitOnLastWindowClosed(false)` es
  obligatorio. Nunca tocar `GameOfLife` ni handles GL desde el hilo Qt.

## Reglas duras (rationale completo en README → Decisiones de diseño)

- Tipos load-bearing: `int64`/`double` en dominio y cámara; `float` solo en
  GPU porque los vértices van rebasados a `scene::Origin`. No ensanchar ejes
  del motor (< 2^20) ni reutilizar los bits 52+ del `CellKey` (metadatos del
  mapa de conteo). Guards de overflow por DIVISIÓN (`kMaxPointsPerUpload`,
  `kStepCeiling`), nunca por producto.
- B3/S23 simultáneo, borde mortal, sin wrap (test_life fija residuos exactos;
  los patrones de referencia se validaron contra un simulador denso
  independiente — mantener esa disciplina en tests nuevos de reglas).
- Clic derecho (pintar) es el ÚNICO método de población; la siembra aleatoria
  se eliminó deliberadamente, no la reintroduzcas.
- LOD siempre activo; geometría de relleno = punto de 1 px desde estado REAL
  (stride continuo `ceil(upp)`, anclas absolutas). `needsRebuild` compara
  contra `stepFor`, nunca contra `computeStep` a secas.
- Bucle de render: dirty-flag + `glfwWaitEventsTimeout(min(0.25 s, tick))`;
  el sondeo corto ES el reloj y existe para el SIGINT — no convertirlo en
  bucle 60 Hz continuo (drivers débiles abortan). Handler SIGINT solo levanta
  un flag atómico; `sigaction` SIN `SA_RESTART` a propósito. Salidas: Ctrl+C →
  `ReturnToMenu`, Ctrl+Q → `Quit`, X → menú.

## Verificación e2e (GUI)

- Con `xdotool` + `xwd`/ffmpeg. Localizar ventanas por PID y LUEGO filtrar por
  `getwindowname` en bucle de poll (`search --pid --name` compite con la
  creación de ventana y los IDs X11 se reusan entre runs). El título del
  tablero es el oráculo: `generacion N — vivas M — paso S` (+ ` — (1px)` con
  población agregada).
- Manejar el panel por TECLADO (decoraciones del WM desalinean clics). Orden
  de foco = orden de creación: Pausa → slider → Avanzar 1 → Limpiar.
- El WM recorta el área cliente (~1266x668 de 1280x720 pedidos) y la cámara
  ajusta al framebuffer INICIAL: derivar matemática de píxeles desde una
  captura de referencia, no desde el tamaño pedido.
- El color del menú solo aparece con TTY y sin `NO_COLOR`; en pipes/logs texto
  plano es el comportamiento correcto (comprobado en e2e).

## Git

- Se trabaja en `main` (remoto `origin/main`; sin ramas/PR por ahora); mensajes
  de commit en español con prefijo (`cambio:`, `funcionalidad:`, `arreglo:`,
  `documentacion:`, `motor:`).
- `.gitignore` solo cubre `build/` y `build-san/` — no commitear output de build.
