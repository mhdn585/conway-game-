# El juego de la vida de Conway — C++ / OpenGL 3.3 / Qt6

Simulador del [juego de la vida](https://es.wikipedia.org/wiki/Juego_de_la_vida)
de Conway sobre un tablero de **1.000.000 × 1.000.000 celdas** (1e12), con
cuadrícula OpenGL decimada por LOD, panel de control Qt (pausa, velocidad
1x–20x, paso a paso, limpiar) y menú de terminal con color para confirmar cada
partida.

Este README es la **única fuente de verdad de la documentación**: las reglas, el
diseño y el porqué de cada decisión viven aquí, no en el código (ver
[Convenciones](#convenciones-del-proyecto)).

## Reglas (B3/S23, simultáneas, borde mortal)

Aplicadas a la vez a todas las células en cada generación:

- **Supervivencia**: una célula viva con 2 o 3 vecinas vivas sigue viva.
- **Muerte por soledad**: una célula viva con menos de 2 vecinas vivas muere.
- **Muerte por superpoblación**: una célula viva con más de 3 vecinas vivas muere.
- **Nacimiento**: una célula muerta con exactamente 3 vecinas vivas revive.

El tablero **no es infinito**: lo que cae fuera del borde está muerto para
siempre. Las células que alcanzan el borde mueren (pierden a sus vecinas
exteriores y, si se quedan con menos de 2, la regla de soledad las remata);
nada envuelve al lado opuesto.

## Características

- **Tablero fijo 1e6 × 1e6** (`life::kBoardSide`): el usuario no elige
  dimensiones ni parámetros de render.
- **Motor disperso**: solo existen las células vivas (vector ordenado de claves
  de 64 bits). Una generación cuesta O(9·población), no O(1e12): el tablero se
  toca únicamente en el vecindario de lo vivo. Tope duro de 8M de células vivas
  (`kMaxLivingCells`): si la siguiente generación lo superaría, el motor se
  niega y el juego se auto-pausa con aviso en el panel.
- **Un único método de células vivas: el clic derecho**. Cada clic pinta o
  despinta una célula bajo el cursor. Vale con la simulación corriendo o
  pausada; sobre un tablero extinguido, pintar reanuda la partida. No hay
  siembra aleatoria (ver [Decisiones de diseño](#decisiones-de-diseño)).
- **LOD adaptativo siempre activo**: la cuadrícula se decima al alejar (paso
  "bonito" 1, 2, 5, 10, 20, 50…; 3 niveles por brillo 0.35/0.60/1.00; bordes
  siempre visibles). El modo plano del visor original se eliminó: con 1e12
  celdas no tiene sentido.
- **Células vivas que nunca desaparecen (el punto de 1 px)**: con celda ≥ 1 px
  se dibuja la celda entera; por debajo, las células se agregan en bloques de
  `computePopulationStride` celdas y cada bloque con **≥ 1 célula viva REAL**
  pinta un punto de exactamente 1 px (anclas en múltiplos absolutos: el patrón
  no "baila" al hacer pan). La agregación sale del estado del motor, no de un
  hash.
- **Panel de control Qt6** (ventana emergente junto a la del tablero):
  Pausa/Reanudar, velocidad **1x–20x** generaciones por segundo, "Avanzar 1
  generación" y "Limpiar", contadores de generación y población y estado
  (corriendo / pausado / extinguido / tope). Cerrar el panel no cierra el juego.
- **Velocidad honesta**: si una generación cuesta más que el intervalo pedido,
  se salta ticks en vez de acumular deuda: la interfaz nunca se congela.
- **Hilos**: el hilo principal es de Qt (panel); el worker posee
  GLFW/OpenGL/motor. Todo el tráfico son `std::atomic` (`app::SimControls`) +
  `glfwPostEmptyEvent()` para despertar al instante. El motor nunca se toca
  desde el hilo del panel.
- **Aritmética de 64 bits y vértices rebaseados**: `int64`/`double` por todos
  lados y vértices `float` relativos a un origen junto a la cámara.
- **Render solo cuando algo cambia** (dirty flag +
  `glfwWaitEventsTimeout(despertador-corto)`): en reposo no se gasta CPU ni
  GPU; el despertador corto es el reloj de la simulación.
- **Ctrl+C** vuelve al menú (señal SIGINT con la terminal enfocada o tecla con
  la ventana del tablero enfocada); **Ctrl+Q** sale del programa.

## Límites

| Qué | Límite | Dónde |
|---|---|---|
| Tablero | 1e6 × 1e6 fijo | `life::kBoardSide` |
| Células vivas simultáneas | 8.000.000 | `life::kMaxLivingCells` (el step se niega) |
| Coordenadas por eje del motor | < 2^20 (huecos los bits 52+ del `CellKey`) | constructor de `GameOfLife` |
| Puntos de población por subida | 2.000.000 (el stride se dobla, comprobado por división) | `life::kMaxPointsPerUpload` |
| Líneas LOD por eje | 2.000.000 (suelo del paso, por división) | `scene::kMaxLodLinesPerAxis` |
| Líneas indexables por buffer | (2^31−1)/2 (tope de `GLsizei`, límite de la API, no decisión del programa) | `scene::kMaxLinesPerBuffer` |
| Zoom-out | 100× el fit | `Camera2D::fit` |
| Zoom-in | el más profundo entre 100× el fit y 64 px/celda | `Camera2D::fit` |

## Requisitos

- Linux con sesión gráfica (X11 o Wayland).
- G++ 13+ (o clang 16+) con soporte de C++20 (`std::format`,
  `std::source_location`).
- CMake ≥ 3.16, pkg-config.
- GLFW 3.x, GLEW, Mesa/OpenGL 3.3 core y **Qt 6 Widgets**:

```sh
sudo apt install build-essential cmake pkg-config libglfw3-dev libglew-dev libgl-dev qt6-base-dev
```

## Compilar y ejecutar

```sh
cmake -S . -B build
cmake --build build -j
./build/conway
```

Al arrancar, el menú pide solo confirmar la partida (el tablero, el LOD y el
método de células ya no se eligen: son fijos). Se pinta con color ANSI cuando
stdout es un TTY y `NO_COLOR` no está definido (lectura estricta: basta con que
la variable exista y no sea vacía); redirigido a fichero o pipe sale en texto
plano:

```
  El juego de la vida (Conway)

  Tablero fijo: 1000000 x 1000000 celdas.

  Controles
    Ratón:      arrastrar = mover  ·  rueda = zoom hacia el cursor
    Células:    clic derecho = pinta/despinta (el tablero arranca vacío)
    Teclado:    Ctrl+C = volver al menú  ·  Ctrl+Q = salir
                (con la ventana del tablero enfocada)
    Panel Qt:   pausa  ·  velocidad 1x-20x  ·  avanzar 1  ·  limpiar

  ¿Jugar una partida nueva? [Enter] jugar · [q] salir:
```

Con la ventana abierta:

| Acción                    | Control |
|---------------------------|---------|
| Moverse por el tablero    | Arrastrar con el botón izquierdo |
| Acercar / alejar          | Rueda del ratón (hacia el cursor) |
| Pintar/despintar una célula viva | **Clic derecho** |
| Pausa, velocidad, paso a paso, limpiar | **Panel Qt** |
| Volver al menú            | **Ctrl+C** (o botón X de la ventana del tablero) |
| Salir del programa        | **Ctrl+Q** (o `q` + Enter en el menú) |

## Tests

La lógica pura (motor, geometría, cámara, validación) está aislada de OpenGL y
de Qt y se prueba con CTest, **6 suites** headless:

```sh
ctest --test-dir build --output-on-failure
ctest --test-dir build -R life -V          # suite suelta, verboso
```

| Suite | Cubre |
|---|---|
| `grid` | modelo 64-bit, mundo en `double`, cuadrículas vacías |
| `gridlod` | `niceStep`/`computeStep`/`stepFor`, niveles, bordes, invariantes, rebasing |
| `camera` | fit/pan/zoom/`lookAt`/aspect, límites de zoom, proyección rebaseada, precisión 2e12 |
| `menu_input` | `parseMenuAnswer` (Enter, q/salir, capitalización, espacios, rechazos) |
| `population` | `cellRangeFor`, stride continuo + doblado por presupuesto, ancho 1 px, agregación desde estado real, anclas absolutas estables al pan, clamps al borde, culling |
| `life` | reglas B3/S23 simultáneas (bloque, blinker, fila4→panal, cuadro3×3→4 blinkers, glider con traslado exacto), **borde mortal** (el glider muere contra la esquina dejando un bloque), R-pentomino (secuencia verificada), toggle/límites, tope `kMaxLivingCells`, invariante de orden |

Convenciones de los suites (no hay framework de tests; cada `tests/test_*.cpp`
es un ejecutable standalone que enlaza `conway_core`):

- Cada suite tiene su helper `check()` que **deduplica las aserciones por línea
  de código** (`std::source_location`): un `check()` dentro de un bucle cuenta
  1, no una vez por iteración, porque las iteraciones dependen del caso y no
  son una métrica estable.
- Una aserción por invariante, no por elemento recorrido.
- Los valores de los patrones clásicos (R-pentomino, glider, residuos) se
  validaron contra un **simulador denso independiente (doble buffer)** antes de
  fijarlos en los tests; mantén esa disciplina para nuevas pruebas de reglas.
- Register suites nuevas en `tests/CMakeLists.txt` vía `add_test`; el nombre
  del test puede diferir del nombre del fichero (`menu_input` ↔
  `test_menuinput.cpp`).

Verificación con sanitizers (obligatoria al dar por hecho un cambio):

```sh
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g"
cmake --build build-san -j && ctest --test-dir build-san --output-on-failure
```

## Arquitectura

```
src/
├── main.cpp            # bucle menú + sesiones; QApplication en el hilo principal,
│                       #   worker std::thread con la ventana GL
├── cli/MenuInput       # menú de confirmación con secciones y color (sin GL/Qt)
├── cli/Term            # colorEnabled()/style(): ANSI solo en TTY y sin NO_COLOR
├── life/               # EL JUEGO (logica pura, dentro de conway_core)
│   ├── GameOfLife      #   - motor disperso B3/S23: step, toggle, clear,
│   │                   #     borde mortal, tope de celulas, revision para el render
│   ├── PopulationGeometry # punto de 1 px DESDE ESTADO REAL: stride/ancho/triangulos
│   └── (CellKey)       #   - clave (col<<32|fila), < 2^20 por eje
├── scene/              # mundo y vista sin OpenGL (testeable)
│   ├── Grid            #   - filas/columnas 64-bit
│   ├── GridLod         #   - niceStep/computeStep/stepFor/buildLodGeometry
│   ├── CellRange       #   - rango de celdas + cellRangeFor (culling)
│   └── Camera2D        #   - pan/zoom/fit + lookAt
├── app/                # ventana GLFW + bucle de simulacion (hilo worker)
│   ├── Application     #   - reloj de generaciones, demandas del panel, LOD,
│   │                   #     rebasing, re-subidas solo cuando cambia
│   ├── SimControls     #   - UNICO canal panel<->simulacion: atomics puros
│   ├── ExitReason      #   - Ctrl+C -> ReturnToMenu, Ctrl+Q -> Quit, X -> menu
│   └── SignalHandler   #   - SIGINT async-signal-safe (flag + poll, sin SA_RESTART)
├── render/             # todo el estado OpenGL aqui (RAII)
│   └── Renderer/Shader/BuiltinShaders  # 3 pares VAO/VBO de lineas + 1 de celulas
└── ui/ControlPanel     # panel Qt6 (hilo principal): pausa, velocidad, acciones, stats
```

La librería estática `conway_core` (`scene/` + `cli/` + `life/`) no incluye
nunca `<GL/glew.h>`, GLFW ni Qt: eso es lo que mantiene las 6 suites headless.
El ejecutable `conway` enlaza `conway_core + Qt6::Widgets + GLFW/GLEW/GL`.
`<GL/glew.h>` debe includearse **antes** de cualquier `gl.h` (GLFW arrastra
`gl.h` en X11): `main.cpp` y `Application.cpp` dependen de ese orden.

Flujo de una sesión: `main` muestra el menú y espera confirmación → construye
`Grid` → `SimControls` + panel (hilo principal) → worker: `Application(grid,
controls)` enmarca la cámara (`fit` del tablero entero) y entra en el bucle:
espera con despertador corto, consume demandas del panel, avanza el reloj de
generaciones, re-sube geometría LOD/población solo si algo cambió y repinta. Al
cerrar la ventana, `ExitReason` decide menú o salida. El worker propaga sus
excepciones con `std::exception_ptr` y `main` las relanza tras unir el hilo.

### Cómo funciona la simulación

```
poblacion = vector ordenado de claves uint64 (col<<32 | fila)
1 generacion:
  mapa plano hash(cellKey) -> (coord | conteo de vecinas | flag viva)   # <= 9N slots
  para cada viva: marcarla viva y sumar 1 a sus 8 vecinas DENTRO del mapa
                  (lo exterior jamas se registra: borde mortal)
  nueva generacion = vivas con 2-3 vecinas  +  muertas con exactamente 3
  ordenar (invariante del vector) y comprobar kMaxLivingCells
```

- El conteo viaja en los bits 52–55 de la clave del mapa y el flag "estaba
  viva" en el bit 56; un slot `~0ULL` (centinela de vacío) no puede confundirse
  con dato válido porque los bits 57+ quedan siempre a 0. Por eso el motor exige
  coordenadas < 2^20 por eje.
- `splitmix64` queda solo como hash de direccionamiento del mapa de conteo (la
  siembra aleatoria ya no existe).
- El render consulta `revision()`: se re-sube población cuando el motor cambió
  (paso, clic, limpiar), no cada frame.

### Cómo funciona el LOD

```
upp = unidades_del_mundo_por_pixel (zoom)          # Camera2D
paso = stepFor(grid, upp)                          # 1,2,5,10,20,50...
     = max(niceStep(12 * upp), niceStep(celda_min_por_presupuesto))
nivel(x) = super si x % 25*paso == 0 o x es borde
         = major si x %  5*paso == 0
         = minor en el resto
```

Cada línea vive en **exactamente un nivel** y los bordes del tablero siempre
van al super: así ningún píxel se dibuja dos veces (sin "engrosamiento" ni masa
gris por solapamiento). La geometría se genera en orden determinista: primero
las verticales (eje x) y luego las horizontales. En core profile el grosor de
línea está limitado a 1 px, así que la jerarquía se expresa por **brillo**
(0.35 / 0.60 / 1.00) y se activa MSAA 4x.

### Las células vivas (el "GL_QUADS" en core profile)

`GL_QUADS` **ya no existe en el core profile 3.3**: cada célula o bloque vivo se
emite como **dos triángulos** (`(v0,v1,v2)` + `(v0,v2,v3)` en orden circular),
buffer `GL_DYNAMIC_DRAW` y `glDrawArrays(GL_TRIANGLES, ...)`. Se dibuja
**primero**, con blending (verde claro, alfa 0.85), y después las líneas: la
estructura de la cuadrícula nunca queda tapada.

La regla de agregación es el **punto de 1 px**: con la celda ≥ 1 px en pantalla
se dibuja la celda completa; por debajo, los bloques se deciden consultando el
estado real de `GameOfLife` (banda visible por búsqueda binaria +
ordenar/unique de bloques ocupados). Coste asumido: en zona sub-píxel la
geometría de población se re-sube casi en cada paso de zoom y tras cada
generación; en reposo no se toca nada.

### Precisión: 64 bits y rebasing

`int64` para coordenadas/pasos, `double` para cámara y proyección, y `float`
solo en la GPU porque los vértices van **relativos a un origen** junto a la
cámara (`scene::Origin`). Sin ese re-baseo, un `float` (~7 dígitos, resolución
~2^-23 de la magnitud) a 2e12 unidades no distingue celdas contiguas. El
re-baseo se dispara cuando la deriva de la cámara supera
`max(media_pantalla, espaciado·2^17)`: exigir que la magnitud local quede por
debajo de `espaciado·2^17` garantiza que dos líneas separadas `espaciado`
unidades se distinguen con holgura (error ≤ espaciado/64), y el margen de una
pantalla evita re-subidas sin motivo. La matriz de proyección se calcula en
`double` y solo la conversión final es `float`.

## Decisiones de diseño

El porqué de las reglas no obvias. Si vas a cambiar algo de esta lista,
actualiza esta sección.

- **Sin siembra aleatoria (solo clic derecho)**: poblar de forma uniforme las
  1e12 celdas del tablero es imposible en memoria (un 0.001 % serían 1e7
  células) y una sopa tan dispersa muere de soledad en 1–2 generaciones; no
  hay región de siembra que la sustituya porque el proyecto prefiere un único
  método honesto: pintar lo que quieres ver. La eliminación fue deliberada —
  no la "restauréis".
- **Borde mortal, nada envuelve**: el exterior del mapa nunca se registra como
  vecino; es la semántica pedida y la que fijan los tests (glider que muere
  contra la esquina con residuo exacto).
- **Tope de 8M células vivas**: dimensionado por el presupuesto de memoria del
  proyecto; un patrón pintable de crecimiento ilimitado (Gosper gun) no puede
  reventar la RAM. Al superarlo el motor **rechaza el paso** (estado intacto),
  la app auto-pausa y reporta `Capped`; reanudar reintenta y un paso exitoso
  limpia el flag. Población 0 = `Finished`; pintar una célula lo revive.
- **Reloj que salta ticks**: si una generación cuesta más que el intervalo, se
  reprograma desde `now` en vez de acumular deuda; la interfaz nunca se
  congela ni "recupera" generaciones en ráfagas.
- **LOD con suelo de presupuesto**: la geometría de líneas se construye ENTERA
  (no se culla a la vista), así que un zoom profundo en una cuadrícula
  extremadamente alargada (ejes de miles de millones, posible en `scene/`
  aunque el juego sea 1e6) pediría miles de millones de vértices.
  `kMaxLodLinesPerAxis` (2e6) pone el suelo cuantizándolo con `niceStep` (para
  no romper la propiedad de "paso bonito") y `Application::needsRebuild`
  compara contra `stepFor` — la MISMA función que genera — para que observado
  y generado no puedan divergir.
- **Zoom asimétrico con suelo absoluto**: alejarse hasta 100× el fit; acercarse
  hasta 100× el fit **o** 64 px/celda, lo que se alcance antes. El suelo
  absolute (64 px) existe porque en cuadrículas enormes el límite relativo deja
  la celda por debajo de 1 px y la rueda se bloquea sin haber visto nunca una
  celda entera; 64 px es holgado porque la celda es la unidad definida por el
  usuario y ni LOD ni relleno la subdividen. `lookAt()` reencuadra sin tocar
  los límites (queda como API testeada; sin llamadores en producción desde la
  eliminación de la siembra).
- **Stride del punto de 1 px continuo, no "bonito"**: `stride = ceil(upp ·
  kPointMinPx)` con `kPointMinPx = 1.0`. Usar `niceStep` "para ahorrar
  re-subidas" destruiría el método: el cambio de stride casi en cada paso de
  zoom es el coste aceptado del punto exacto. El doblado por presupuesto
  (`kMaxPointsPerUpload`, comprobación por división para no desbordar int64)
  SIEMPRE aplica, y las anclas son múltiplos ABSOLUTOS del stride para que el
  patrón no baile al hacer pan.
- **Alfa 0.85 en las células**: los puntos de 1 px se aliasarían demasiado si
  fueran opacos, pero un alfa bajo borraría el verde bajo las líneas; 0.85 es
  el equilibrio (color RGB 0.55/1.00/0.62 sobre negro).
- **Brillo en vez de grosor de línea**: `glLineWidth` está capado a 1 px en el
  core profile de Mesa; la jerarquía LOD se expresa con 0.35/0.60/1.00.
- **SIGINT async-signal-safe**: el handler solo levanta un flag atómico que el
  bucle polea (llamar a GLFW dentro de un signal handler no es seguro). El
  `sigaction` se instala SIN `SA_RESTART` a propósito: así un Ctrl+C también
  interrumpe el `getline` bloqueante del menú. Con la ventana del tablero
  enfocada, el Ctrl+C llega como tecla GLFW (`handleKey`), no como señal.
- **Salidas de sesión**: Ctrl+C (tecla o señal) → `ReturnToMenu`; Ctrl+Q →
  `Quit`; botón X → `CloseButton` (equivalente a volver al menú). `main` vuelve
  al menú con cualquier motivo menos `Quit`.
- **Poll corto = reloj**: el bucle bloquea en `glfwWaitEventsTimeout(min(0.25 s,
  siguiente generación))`; el sondeo existe para el SIGINT y el despertador
  corto ES el reloj. No convertirse en un bucle continuo a 60 Hz: drivers
  débiles (p. ej. crocus, `GL_MAX_ELEMENTS_VERTICES=3000`) abortan al
  re-rasterizar grids grandes.
- **Consumir el error espurio de GLEW**: tras `glewInit()` algunos drivers
  dejan un `GL_NO_ERROR` pendiente; se limpia con `(void)glGetError()` para que
  el primer error real reportado no sea culpa de la inicialización.
- **Orden de destrucción GL**: la ventana GLFW se declara ANTES que el renderer
  para destruirse DESPUÉS: `Shader`/`Renderer` liberan VAO/VBO/programas que
  exigen contexto vivo.
- **`CellKey` empaqueta columna en los bits altos** (`(col<<32)|row`): el orden
  del vector es lexicográfico x-primero, la búsqueda binaria es barata y los
  bits 52+ quedan libres para los metadatos del mapa de conteo.
- **`Grid` guarda lo pedido** (solo clampa negativos): 0 filas o 0 columnas es
  una cuadrícula sin celdas, no una de 1×1 disfrazada; los generadores
  devuelven geometría vacía.
- **Culling por rango con floor/ceil en double**: la celda `c` ocupa `[c, c+1)`,
  así que el rectángulo de vista toca las celdas `floor(lo)..ceil(hi)−1`
  clampeadas; a escala ≤ 2e12 esos `floor`/`ceil` siguen siendo exactos. Un
  rectángulo enteramente exterior se marca vacío (el clamp lo colapsaría a una
  franja de borde).
- **Sin coma flotante en el dominio del menú**: el menú ya solo confirma
  (Enter/q); el parser `cli::parseMenuAnswer` es puro y headless-testable, y
  el color (`cli/Term`) se apaga con `NO_COLOR` o sin TTY para que logs y
  pipes salgan limpios.

## Convenciones del proyecto

- **El código no lleva comentarios de documentación ni narrativa**: el
  rationale vive en este README (secciones anteriores) y las instrucciones para
  agentes en `AGENTS.md`. Se conservan solo marcadores estructurales: cierre
  de namespace (`} // namespace x`), hints de argumento (`/*size=*/2`,
  parámetros anónimos `int /*error*/`) y banners de sección (`// --- x ---`).
  No re-añadir comentarios explicativos al tocar el código.
- Todo lo visible para el usuario (README, menú de terminal, textos del panel)
  está en español; los identificadores y el código, en inglés/español mixto
  como está hoy.
- Commits atómicos con mensaje en español y prefijo del tipo
  (`cambio:`, `funcionalidad:`, `arreglo:`, `documentacion:`, `motor:`).

## Rendimiento medido (4 núcleos, g++ 14 -O2)

| Caso | Tiempo |
|---|---|
| Pintar un bloque de 1M células (1000×1000, clics por API) | 0.05 s |
| Generación con 1M células | ~0.2 s; colapsa a miles y luego <6 ms |
| 20x con ~25k células | se cumple (20 gen/s sostenidos) |
