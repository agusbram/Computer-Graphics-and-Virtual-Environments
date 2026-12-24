# Arquitectura del proyecto (constancia para más adelante)

Apunte de referencia con la arquitectura en capas propuesta en la clase
(11 de septiembre, filmina de arquitectura) para el proyecto integrador
(*Simulador de Acrobacias Aéreas*). Se fue aplicando **práctico por
práctico** (ver "Cómo encaja con lo que ya existe"). En el proyecto final el
usuario decidió seguirla **tal cual, al 100 %** (T9, decisiones 29 a 36 de
`ProyectoFinal-Decisiones.md`): lo que falta está en la última sección,
"Revisión del 24-dic".

---

## Visión de capas (de abajo hacia arriba)

```
  ┌─────────────────────────────────────────────────────────────┐
  │  Capa de aplicación                                         │
  │  (punto de entrada, game loop, orquestación)                │
  │  └── Application · main.cpp                                 │
  └─────────────────────────────────────────────────────────────┘
                            ▲
  ┌─────────────────────────────────────────────────────────────┐
  │  Capa de sistemas                                           │
  │  (subsistemas independientes, SIN dependencias cruzadas)    │
  │  ├── FDM            física de vuelo                         │
  │  ├── InputHandler   teclado / joystick                      │
  │  ├── CameraSystem   3 vistas, matrices                      │
  │  ├── Scene          terreno, skybox, modelo                 │
  │  ├── HUD            instrumentos, overlay 2D                │
  │  ├── GameLogic      checkpoints, maniobras                  │
  │  └── Renderer       pipeline OpenGL, draw calls, estado GPU │
  └─────────────────────────────────────────────────────────────┘
                            ▲
  ┌─────────────────────────────────────────────────────────────┐
  │  ResourceManager (transversal)                              │
  │  shaders · texturas · modelos                               │
  └─────────────────────────────────────────────────────────────┘
                            ▲
  ┌─────────────────────────────────────────────────────────────┐
  │  Estructuras de datos compartidas (SOLO datos, sin lógica)  │
  │  ├── FlightData     pitch, roll, hdg…                       │
  │  ├── CircuitState   waypoints…                              │
  │  └── CameraData                                             │
  └─────────────────────────────────────────────────────────────┘
```

### Lectura

1. **Abajo de todo** está la *estructura de datos compartidas*: son datos
   planos, sin lógica, que viajan entre capas.
2. **Arriba de los datos** está el *ResourceManager* (transversal): toca disco
   y provee shaders, texturas y modelos por nombre a quien los pida.
3. **Arriba** viene la *capa de sistemas*: subsistemas independientes entre sí,
   sin dependencias cruzadas.
4. **Arriba de todo**, la *capa de aplicación* (`Application · main.cpp`):
   inicializa, corre el game loop y orquesta.

---

## Detalle de cada módulo

| Módulo | Capa | Responsabilidad | NO hace |
|---|---|---|---|
| `Application · main.cpp` | aplicación | inicializa todo, corre el game loop, orquesta | lógica de negocio |
| `ResourceManager` | transversal | carga y cachea shaders, texturas y modelos por nombre | nada gráfico directo |
| `Shader` | infraestructura | compila (P09: varios archivos por etapa + `#version`), linkea y setea uniforms | decidir qué se dibuja |
| `Mesh` | infraestructura | posee VAO/VBO/EBO, carga bytes | saber qué representa |
| `Texture` (P08) | infraestructura | posee una textura de la GPU (2D / cubemap / 1D): 4 etapas DSA, mipmaps, muestreo | leer archivos (eso es de `ResourceManager`) |
| `primitives` | infraestructura | genera geometría a partir de medidas | saber dónde va |
| `Aircraft / Scene` | sistemas | qué modelos hay y dónde está cada uno | emitir draw calls |
| `Renderer` | sistemas | emite draw calls, gestiona estado de GPU | física, lógica |
| `FDM` | sistemas | física de vuelo | — |
| `InputHandler` | sistemas | teclado / joystick | — |
| `CameraSystem` | sistemas | 3 vistas, matrices | — |
| `DiaNoche` (P09) | sistemas | reloj del día: la hora, la dirección y el color del sol; de noche, la luna y el brillo del cielo; el peso del crepúsculo | dibujar, OpenGL |
| `HUD` | sistemas | instrumentos, overlay 2D | — |
| `GameLogic` | sistemas | checkpoints, maniobras | — |

### Estructuras de datos compartidas (solo datos)

| Estructura | Contenido |
|---|---|
| `FlightData` | pitch, roll, hdg (rumbo), etc. |
| `CircuitState` | waypoints (circuito / checkpoints) |
| `CameraData` | datos de la cámara |
| `Iluminacion` (P09) | sol (dirección, color), luz ambiente, niebla (color y visibilidad), modo de verificación del suelo (tecla B), Phong/Blinn-Phong (tecla R), corrección gamma (tecla C) y modo del halo del sol (tecla Y): un solo lugar, lo leen los tres programas |
| `Material` (P09) | coeficientes de Phong de una pieza `{kd, ks, ns}`: viaja en el `RenderItem` en lugar del color |
| `ShaderSource` (P09) | fuente de un programa: lista de archivos por etapa (lo llena `ResourceManager`, lo compila `Shader`) |

### Criterio para módulos nuevos (por funcionalidad)

- **Input / física** → todo lo que toca hardware de entrada o el FDM.
- **Lógica / CG** → todo lo que implementa un requerimiento del programa o de
  computación gráfica.
- **Transversal** → orquestación y pipeline de GPU.
- **Infraestructura / datos** → recursos y estructuras compartidas, sin lógica.

---

## Cómo encaja con lo que ya existe (Prácticos 01–04)

La arquitectura es el **destino**; el código actual ya da pasos hacia ella:

- `Aircraft` (Práctico 04) ≈ la parte "modelo" de **Scene**: qué modelos hay y
  dónde está cada uno. Encapsula la composición para que el día del `.obj` solo
  cambie `init()`.
- `RenderItem` + `Aircraft::collect()` ≈ el **contrato que consumirá el
  `Renderer`**: una lista de piezas ya transformadas, listas para dibujar.
- `Shader` / `Mesh` / `ResourceManager` / `primitives` ≈ infraestructura ya
  separada (la base de la tabla de arriba).
- El loop de dibujo vive todavía en `main` (así lo pide el Práctico 04).

### Cuándo se aplica

- **Cámara (Unidad VII)** ✔ — ya implementado en el Práctico 05: `CameraSystem`
  (cámara orbital, `CameraData`/`CameraCommand`) e `InputHandler` (mouse). El
  `Renderer` real y las "3 vistas" del sistema de cámaras quedan para más
  adelante.
- **FDM / game loop** ✔ — ya implementado en el Práctico 06: la librería
  `dlfdm` (FDM, caja negra), `InputHandler` con teclado, `FlightData` como
  estructura compartida y el game loop de paso fijo en `main`.
- **Terreno (Unidad VIII)** ✔ — ya implementado en el Práctico 07: el módulo
  `Terrain` (malla generada por heightmap de ruido, normales, recorte de cara
  trasera, ventana infinita) y `Alturas` (fuente de alturas desacoplada). Es la
  parte "terreno" de `Scene`.
- **LOD del terreno** ✔ — parte del Práctico 07: `Terrain` pasa a ser un
  **geometry clipmap** (varios niveles anidados, un `RenderItem` por nivel,
  geomorphing en `solid.vs`). Como mejora leve se agrega **niebla** lineal en
  `solid.fs` (tema del Práctico 09, donde se mejorará). La interfaz
  `init/update/collect` no cambió: el `main` sigue sin conocer los niveles.
  Ver `docs-clipmaps/Geometry-Clipmaps.md`. (Desde el Práctico 08 ese código
  vive en `terreno.vs` / `terreno.fs`.)
- **Texturas y cielo** ✔ — Práctico 08:
  - `ResourceManager` carga **imágenes** (`ImageData`, stb_image): es su rol de
    "transversal: shaders · texturas · modelos".
  - `Texture` es infraestructura, igual que `Mesh`: el dueño del recurso de GPU.
  - `Skybox` es la parte **"skybox" de `Scene`**: cubemap o degradé, más el suelo
    continuado. Es dueño de su cubo, sus texturas y su shader.
  - `RenderItem` suma un puntero **no dueño** a la textura: el contrato con el
    futuro `Renderer` sigue siendo "una lista de piezas listas para dibujar".
  - Hay **un programa por tipo de objeto** (terreno, aeronave, fondo). `main`
    elige con cuál dibujar cada lista, que es justamente lo que un `Renderer`
    haría.

  Ver `Practico08-Decisiones.md`.
- **Iluminación y niebla** (Práctico 09): código GLSL común ✔,
  terreno iluminado (Phong) ✔, avión iluminado (material en el `RenderItem`,
  matriz normal calculada al dibujar) ✔, niebla exponencial (terreno, avión y
  cielo) ✔, corrección gamma en el código común ✔, opcional halo del sol ✔,
  opcional día/noche: pasos 1 ✔, 2 ✔, 3 ✔ y 4 ✔ (el sistema `DiaNoche`, sin
  dependencias: solo glm; la noche y la luna; el crepúsculo: `DiaNoche` da
  solo el peso y los colores son del `Skybox`, dueño de sus degradés; las
  estrellas: `DiaNoche` da el peso y el giro del cielo, y las genera
  `fondo.fs`, sin imágenes); opcional curvatura de la Tierra ✔ (el sistema
  `Curvatura`, sin dependencias: solo glm; sus cuentas, en GLSL, en
  `curvatura.glsl`, compartido por el fondo y el vertex shader del terreno).
  Ver `Practico09-Decisiones.md`.
- **Modelo del S-211** ✔ (proyecto final, T4): el `ResourceManager`
  carga **modelos** (`load_model_obj`), completando su rol de "shaders ·
  texturas · modelos". La lectura la hace `LectorOBJ` (infraestructura, C++
  puro) con la biblioteca TinyOBJLoader, como stb_image con las imágenes:
  devuelve un `ModeloOBJ` (**solo datos**: los materiales y una `MeshData` por
  material). (Primero fue un lector propio del `.ac`; decisiones 26 a 28.) El lector no conoce la escena: el
  cambio de ejes y la escala los hace `Aircraft::init(modelo, largo)` (Parte 2,
  hecha): el único lugar que cambió, como se previó en el P04; `update()` y
  `collect()` siguen iguales. `Aircraft` recibe el modelo ya leído: no conoce al
  `ResourceManager` ni los archivos. Ver `ProyectoFinal-Decisiones.md`.
- **HUD**: el módulo `HUD`.
- **Circuito / maniobras**: `CircuitState` + `GameLogic`.
- **`Renderer`** (pendiente: se hace **después del S-211 y antes de las
  cámaras, el HUD y el circuito**, proyecto final, decisión 1): sacar el dibujo
  de `main`. Ver "Estado actual frente a la propuesta" y, con lo decidido el
  24-dic (la filmina completa), "Revisión del 24-dic".

No conviene crear los módulos vacíos antes de tiempo: cada capa llega con su
práctico.

---

## Estado actual frente a la propuesta (revisión del 25-nov, Práctico 09)

Revisión de **todo el proyecto** hasta la Parte 4 del Práctico 09, contra la
filmina de arquitectura del 11 de septiembre (`Clase 11 septiembre.md`). Se
revisó **qué incluye cada archivo** (`#include`) y **qué módulos llaman a
OpenGL**.

**Resumen.** La base sigue la propuesta: los datos compartidos, la
infraestructura y los sistemas están separados y **ningún sistema depende de
otro**. Lo que falta es la capa del **`Renderer`**: hoy **dibuja `main`**, y la
filmina dice que *"main orquesta todo, gestiona los módulos y ejecuta el
programa. **No dibuja ni crea modelos**"*.

> **Decisión (25-nov):** se deja anotado para hacerlo **más adelante**. Primero
> se termina el Práctico 09 (Parte 5, corrección gamma, y los opcionales: halo
> del sol → día/noche → curvatura de la Tierra).

### Lo que cumple

| Regla de la filmina | Cómo está en el código | |
|---|---|---|
| Sistemas **sin dependencias cruzadas** | `Aircraft`, `Terrain`, `CameraSystem`, `InputHandler` y `Skybox` no se incluyen entre sí. Se comunican por **datos**: `InputHandler` → `CameraCommand` → `CameraSystem`; el FDM → `FlightData` → `Aircraft`. | ✔ |
| `ResourceManager`: carga y cachea, **nada gráfico directo** | 0 llamadas a OpenGL. | ✔ |
| `Shader`: compila, linkea y setea uniforms; **no decide qué se dibuja** | P09: varios archivos por etapa y `#version`. No sabe qué objeto dibuja. | ✔ |
| `Mesh`: VAO/VBO/EBO; **no sabe qué representa** | Recibe un `MeshData` y lo sube. | ✔ |
| `primitives`: genera geometría; **no sabe dónde va** | Solo depende de `MeshData`; 0 llamadas a OpenGL. | ✔ |
| `Aircraft` / `Scene`: qué modelos hay y dónde; **no emite draw calls** | `Aircraft` y `Terrain` solo llenan listas de `RenderItem` con `collect()`; 0 llamadas a OpenGL. | ✔ (salvo `Skybox`, ver abajo) |
| El modelo **encapsulado en una clase** (para el día del `.obj`) | `Aircraft`: cambiar las primitivas por un `.obj` solo toca `init()`. | ✔ |
| Estructuras compartidas **solo datos** | `CameraData`, `CameraCommand`, `Material`, `MeshData`, `ShaderSource`, `RenderItem`. | ✔ (salvo `Iluminacion` y `FlightData`, ver abajo) |
| HUD, GameLogic, CircuitState | Todavía no existen, a propósito: "cada capa llega con su práctico". | — |

### Mapa de dependencias (quién incluye a quién, 25-nov)

```
Datos (no incluyen nada del proyecto):
  CameraData · CameraCommand · Material · MeshData · ShaderSource · FlightData(*)
  Iluminacion(*) → Shader          ← no es "solo datos" (punto 3)

Infraestructura:
  Mesh → MeshData        Primitives → MeshData
  Shader → ShaderSource  ResourceManager → ShaderSource, ModeloOBJ, LectorOBJ (final)
  LectorOBJ → ModeloOBJ → MeshData; LectorOBJ → tiny_obj_loader.h   ← proyecto final (23-dic)
  Texture.cpp → ResourceManager    ← solo por ImageData (punto 4)

Sistemas (ninguno incluye a otro sistema):
  Aircraft     → FlightData, Material, Mesh, ModeloOBJ, RenderItem, Texture   ← ModeloOBJ desde el proyecto final
  Terrain      → Mesh, MeshData, RenderItem, Texture
  CameraSystem → CameraData, CameraCommand
  InputHandler → CameraCommand
  Skybox       → Iluminacion, Mesh, ResourceManager, Shader, Texture
  DiaNoche     → (nada del proyecto: solo glm)     ← agregado el 26-nov (día/noche)

Aplicación:
  main.cpp → todos                  ← y además DIBUJA (punto 1)
```

### Dónde no la sigue

**1. No hay `Renderer`: dibuja `main`.** Es lo más importante.

- `main.cpp` tiene **1098 líneas**; la función `main()` sola, unas **630**. Es
  el "`main.cpp` gigante" que este apunte quería evitar desde el principio.
- En `main` están las ubicaciones de los uniforms de cada pieza
  (`UniformsPieza`, `UniformsEscena`), `dibujar_items()` con el
  `glDrawElements`, el `glClear` y el estado de la GPU (prueba de profundidad,
  recorte de caras traseras, MSAA).
- Ya estaba anotado arriba ("el loop de dibujo vive todavía en `main`, así lo
  pide el Práctico 04"), pero desde entonces `main` creció con cada práctico.

**2. El `Skybox` se dibuja solo.** `Skybox::draw()` hace su propio
`glDrawElements` y cambia el estado de la GPU (`glDepthFunc(GL_LEQUAL)`,
`glDisable(GL_CULL_FACE)`). Es parte de **Scene**, que según la tabla "NO
emite draw calls". Fue una decisión del P08 ("es dueño de su cubo, sus
texturas y su shader"). Según la filmina, debería **entregar** lo que hay que
dibujar y que lo dibuje el `Renderer`.

**3. `Iluminacion` no es "solo datos".** Está en la tabla de estructuras
compartidas, pero `Iluminacion.h` incluye `Shader.h` y declara
`buscar_uniforms_iluminacion()` y `enviar_iluminacion()`: buscar y enviar
uniforms es trabajo del `Renderer`. También tiene `sol_con_elevacion()`, una
cuenta.

**4. Detalles menores.**

- `FlightData` incluye `dlfdm/defines.h` y trae la conversión `to_world()`
  (NED → escena): un dato que conoce al FDM.
- `ImageData` vive en `ResourceManager.h`, así que `Texture.cpp` incluye al
  `ResourceManager` solo por ese struct. `ShaderSource` y `MeshData` ya tienen
  su propio encabezado.
- Las teclas de depuración y de opciones (B, X, R, J, N, K, L, RePág/AvPág…)
  están en el `key_callback` de `main` (unas 130 líneas), con su estado en
  `AppContext`. El módulo de teclado de la filmina es el `InputHandler`, que
  hoy solo maneja los mandos de vuelo y la cámara.

### Plan para hacerlo (a futuro)

De lo más barato y seguro a lo más caro:

| Paso | Qué se hace | Riesgo |
|---|---|---|
| 1 | **`Iluminacion` solo datos**: el struct queda en `Iluminacion.h`, sin `Shader.h`. `buscar_uniforms_iluminacion` / `enviar_iluminacion` pasan al `Renderer` (o a un archivo propio mientras no exista). | Bajo |
| 2 | **`ImageData.h` propio**, como `MeshData.h` y `ShaderSource.h`: `Texture` deja de incluir al `ResourceManager`. | Bajo |
| 3 | **`FlightData` sin `dlfdm`**: `to_world()` pasa al lado del FDM (un adaptador donde se usa el solver). | Bajo |
| 4 | **Módulo `Renderer`**: recibe las listas de `RenderItem` (malla + matriz de modelo + material + textura), la **cámara** y la **luz**, y dibuja. Se lleva `UniformsPieza`, `UniformsEscena`, `dibujar_items()`, el envío de la iluminación, el `glClear` y el estado de la GPU. `main` queda en: inicializar, correr el game loop, pedir los `collect()` y pasarle las listas al `Renderer`. Es exactamente lo que dice la filmina: el `Renderer` "**no sabe** cómo se construye el avión ni el cielo: sólo recibe la malla a dibujar + la matriz modelo + la cámara". | Medio: toca **todo** el dibujo |
| 5 | **El fondo lo dibuja el `Renderer`**: el `Skybox` entrega su cubo, sus texturas y sus parámetros (`ParametrosFondo`), y el `Renderer` tiene un camino aparte para el fondo, porque necesita su propio estado de profundidad y de caras. | Medio |
| 6 | **Teclas al `InputHandler`**: las de opciones pasan a ser comandos (como `CameraCommand`), y `main` solo los aplica. | Bajo, pero largo |

**Cómo verificar después de cada paso:** la misma escena tiene que verse
igual. Probar los tres programas (terreno, avión, fondo) y todas las teclas de
verificación del P09: B, X, R, J, N, K y L. Los tests (`test_rm`,
`test_primitives`, `test_normales`) tienen que seguir pasando.

---

## Revisión del 24-dic: lo que falta para cubrir la filmina al 100 % (proyecto final, T9)

El usuario pidió seguir la filmina **tal cual** (págs. 11 y 12 de
`05-CGyAV - Presentacion practico - 11Sep26.pdf`, la presentación del P04).
Se comparó **caja por caja** con el código del 24-dic (después del S-211,
commit `32c8b0e`). Las decisiones que salieron son la 29 a la 36 de
`ProyectoFinal-Decisiones.md`.

**Los colores de la filmina** coinciden con los cuatro criterios de su tabla:
rojo = input/física (FDM, InputHandler, CameraSystem), verde = lógica/CG
(Scene, HUD, GameLogic), violeta = transversal (Application y Renderer: la
orquestación y el pipeline de la GPU), gris = infraestructura/datos
(ResourceManager y las estructuras compartidas).

| Caja de la filmina | Qué pide | Cómo estaba (24-dic) | Qué falta |
|---|---|---|---|
| Application · main.cpp | Inicializar, correr el game loop y orquestar. "No dibuja ni crea modelos" (clase del 11-sep). | 1643 líneas: dibuja, compila los shaders, es dueño de las texturas, calcula la luz de cada cuadro y atiende 26 teclas. | Que haga solo lo suyo (pierde más de 600 líneas). |
| FDM | Física de vuelo. | La librería `dlfdm`, usada directo desde `main`. | La clase `FDM` (decisión 33). |
| InputHandler | Teclado y joystick. | Los mandos y el mouse ✔; las teclas de opciones están en el `key_callback` de `main`. | Pasarle esas teclas (decisión 34). Joystick: opcional. |
| CameraSystem | 3 vistas, matrices. | 1 vista (la orbital). | La cabina y la *fly-by* (T6). |
| Scene | Terreno, skybox y modelo; **no emite draw calls**. | Tres clases sueltas que coordina `main`; el `Skybox` se dibuja solo. | La clase `Scene` (decisión 30) y el fondo como datos. |
| HUD | Instrumentos, overlay 2D. | No existe. | T5. |
| GameLogic | Checkpoints y maniobras (las maniobras quedaron sin efecto: requisito 10). | No existe. | T7. |
| Renderer | Pipeline OpenGL, draw calls, estado de la GPU. | **No existe:** dibujan `main` y el `Skybox`. | **T9** (decisiones 31, 32 y 35). |
| ResourceManager | Carga y cachea shaders, texturas y modelos; nada gráfico. | ✔ Completo (desde el S-211, también modelos), sin llamadas a OpenGL. | — |
| FlightData | Datos de vuelo (pitch, roll, hdg…), sin lógica. | Incluye `dlfdm/defines.h` y trae `to_world()`. | Solo datos (decisión 33); en T5, velocidad, altitud y velocidad vertical (el "…"). |
| CircuitState | Waypoints. | No existe. | T7. |
| CameraData | Datos de la cámara. | Vista y proyección; el ojo lo calcula `main` con `inverse(vista)`. | Agregar el ojo. |

**Lo que ya cumplía:** `Shader`, `Mesh` y `primitives` hacen lo de la tabla
(y también `Texture` y `LectorOBJ`, que se agregaron después), y **ningún
sistema incluye a otro** ("sin dependencias cruzadas"). Dos estructuras que no
son solo datos: `Iluminacion` (incluye `Shader.h` y envía uniforms: trabajo
del `Renderer`) e `ImageData` (vive dentro de `ResourceManager.h`).

### El plan (T9 ampliada)

Cada parte deja el programa **igual a la vista** (capturas antes y después,
todas las teclas y los seis tests):

1. ✔ Carpetas por capa, solo mover archivos (decisión 29; hecha el 24-dic).
2. El `Renderer` dibuja el terreno y el avión; `Iluminacion` queda solo datos.
3. El `Renderer` dibuja también el fondo; el `Skybox` entrega datos.
4. La clase `FDM`; `FlightData`, `CameraData` e `ImageData`, solo datos.
5. La `Scene`.
6. Las teclas de opciones en el `InputHandler`.

El orden es el de la decisión 38, y la capa de aplicación sigue siendo
`main.cpp`, más corto (decisión 37: el profesor no propone una clase
`Application`). Después, cada caja que falta
llega con su tarea: las 3 vistas de `CameraSystem` (T6), el `HUD` y la
segunda pasada del `Renderer` (T5), `CircuitState` y `GameLogic` (T7). Con T7
existen las 12 cajas de la filmina.

**El orden del cuadro** (decisión 35, de la clase del 18/11): borrar → opacos
(terreno, avión, aros) → fondo (`z = w`) → translúcidos → HUD. Cada pasada se
programa cuando llega su contenido.

### Las carpetas (Parte 1, 24-dic)

```
src/
├── main.cpp            aplicación (Application · main.cpp, decisión 37)
├── sistemas/           CameraSystem, InputHandler (después: Renderer, FDM, HUD, GameLogic)
│   └── escena/         Aircraft, Terrain, Skybox, DiaNoche, Curvatura (después: Scene)
├── infraestructura/    ResourceManager, LectorOBJ, Shader, Mesh, Texture, Primitives
└── datos/              FlightData, CameraData, CameraCommand, Iluminacion, Material,
                        RenderItem, MeshData, ShaderSource, ModeloOBJ (después: CircuitState)
```

Cada `#include` lleva su carpeta (`#include "infraestructura/Mesh.h"`), así que
las dependencias entre capas se ven en el código. **Mapa del 24-dic**, quién
incluye a quién (sin contar el propio `.h`):

```
datos/:            ModeloOBJ -> MeshData
                   Iluminacion -> infraestructura/Shader              <- Parte 2 lo saca
                   RenderItem -> Material, infraestructura/Mesh, Texture  <- Parte 4: declarar las clases
                   FlightData -> dlfdm/defines.h (to_world)           <- Parte 4
infraestructura/:  Mesh, Primitives -> datos/MeshData;  Shader -> datos/ShaderSource
                   LectorOBJ -> datos/ModeloOBJ;  ResourceManager -> datos/ModeloOBJ, ShaderSource, LectorOBJ
                   Texture.cpp -> ResourceManager (solo por ImageData)  <- Parte 4
sistemas/:         CameraSystem -> datos/CameraCommand, CameraData;  InputHandler -> datos/CameraCommand
                   escena/Aircraft -> datos/(FlightData, Material, ModeloOBJ, RenderItem), infraestructura/(Mesh, Texture)
                   escena/Terrain  -> datos/(MeshData, RenderItem), infraestructura/(Mesh, Texture)
                   escena/Skybox   -> datos/Iluminacion, infraestructura/(Mesh, ResourceManager, Shader, Texture, Primitives)
                   escena/DiaNoche, escena/Curvatura -> nada del proyecto (solo glm)
main.cpp:          todos
```

**Ningún sistema incluye a otro**, y ni los datos ni la infraestructura incluyen
un sistema.
