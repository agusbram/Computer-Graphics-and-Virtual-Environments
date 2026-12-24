# CGyAV — Proyecto OpenGL (template + Prácticos 01 a 09 + proyecto final)

Proyecto base de **Computación gráfica y ambientes virtuales (0494)** — CRUC-IUA.
Template de aplicación OpenGL moderna (core profile 4.6) con GLFW + GLAD sobre el
que se desarrollan los prácticos del proyecto integrador
(*Simulador de Acrobacias Aéreas*):

- **Práctico 01** — triángulo con shaders en archivos + módulo `ResourceManager`.
- **Práctico 02** — *Del triángulo a la malla*: cubo indexado (24 vértices / 36
  índices, un color por cara) dibujado con los módulos `Mesh`, `Shader` y
  `primitives`; el `main.cpp` queda sin recursos propios de OpenGL.
- **Práctico 03** — *Primitivas paramétricas y matriz de modelo*: tupla con
  normal y UV (sale el color), `cylinder()`/`cone()` generados por parámetros,
  uniform en `Shader` (color y matriz de modelo) y una escena con cuatro
  piezas.
- **Práctico 04** — *Armado de la aeronave*: un solo modelo compuesto por
  varias primitivas (nariz, fuselaje, cola, alas y empenajes) encapsulado en
  el módulo `Aircraft`, con matrices locales fijas y una pose
  (posición + orientación) recalculada por cuadro; verificado con un cabeceo
  oscilante alrededor del centro de gravedad.
- **Práctico 05** — *Cámara en la escena*: la "caja negra" `uAjuste` se
  reemplaza por matrices de vista y proyección en perspectiva (`glm::lookAt` +
  `glm::perspective`), con una cámara orbital (`CameraSystem`) controlable con
  el mouse (`InputHandler`) y proyección recalculada al redimensionar.
- **Práctico 06** — *FDM, game loop e input*: se integra la librería de
  dinámica de vuelo `dlfdm` (`libs/dlfdm`), se sincronizan los dos relojes con
  un **game loop de paso fijo + acumulador**, se amplía `InputHandler` con
  **teclado** (cuatro mandos con rampas + comandos discretos por callback) y se
  lleva la salida del FDM a la escena con `to_world()` (NED → escena).
- **Práctico 07** — *Terreno procedural*: malla de terreno indexada (N×N celdas)
  generada a partir de un *heightmap* de **ruido procedural** (FastNoiseLite),
  con **normales** por diferencias centradas y **eliminación de superficies
  ocultas** (z-buffer + recorte de cara trasera); **terreno infinito** (la
  ventana sigue al avión) y modo **malla de alambre** (tecla F).
  - *Niveles de detalle (LOD)* (parte del Práctico 07): **geometry clipmaps**
    (Losasso & Hoppe 2004). La ventana única se reemplaza por 5 grillas
    anidadas de 128×128 celdas con paso que se duplica por nivel (51 km de
    lado). Etapa 1: anillos con hueco que siguen al avión. Etapa 2:
    **geomorphing** en el vertex shader + triángulos de área cero (sin grietas
    ni *popping*).
  - *Niebla* (mejora leve, adelanto del Práctico 09): niebla lineal en el
    fragment shader que oculta el borde del terreno; en el P09 (Parte 4) pasó
    a ser exponencial.
- **Práctico 08** — *Texturas y cielo*: imágenes decodificadas con
  **stb_image** en `ResourceManager` y subidas a la GPU por el módulo
  **`Texture`** (DSA, 4 etapas, mipmaps); **pasto** en el terreno con
  coordenadas de textura en coordenadas de mundo (continuas entre los niveles
  del LOD); verificación de las `(u, v)` de las primitivas con una **imagen de
  prueba asimétrica**; **chapa** CC0 en el avión; **cielo** con un *cubemap*
  (módulo `Skybox`, vista sin traslación, método `z = w`) o un **degradé 1D**;
  y **suelo continuado** en el fondo para tapar la banda del "problema de la
  altitud".
- **Práctico 09** — *Iluminación y niebla* (completo: las 5 partes y los 3 opcionales):
  - *Parte 1* ✔: la iluminación como **código GLSL compartido**.
    `iluminacion.glsl` se pega delante de cada fragment shader (`glShaderSource`
    con varias cadenas). La línea `#version` la agrega `Shader`, y los errores
    informan el archivo y la línea. Los parámetros de la luz y la niebla están en
    un único lugar de la CPU (struct `Iluminacion`), que se envía a los tres
    programas.
  - *Parte 2* ✔: el **terreno iluminado** por el sol (Phong, luz direccional).
    La malla y el suelo continuado usan la misma función y el mismo material
    (`kd` = textura, `ks` = 0). Normales del terreno corregidas: diferencias
    centrales también en el borde (grilla de alturas con margen) y
    **geomorphing de la normal**. Teclas `B`, `O`/`P`, `H`.
  - *Parte 3* ✔: la **aeronave iluminada**. `Material {kd, ks, ns}` en el
    `RenderItem` en lugar del color (la textura multiplica a `kd`; brillo según
    la apariencia: mate, metal, plástico). **Matriz normal** calculada en la CPU
    por pieza. La nariz y la cola salen de un cono unitario estirado, y el ápice
    del cono tiene un vértice por gajo. Teclas `V`, `X`, `R` (Blinn-Phong). (La
    `X` se sacó en el proyecto final: con el S-211 no cambiaba nada.)
  - *Parte 4* ✔: **niebla exponencial**, `f = 1 − e^(−d/V)` con visibilidad
    `V = 6 km` (98,6 % en el borde del clipmap; 10 km desde la Parte 5), en el código común: terreno,
    suelo continuado y avión a la vez. El cielo se funde con la niebla cerca del
    horizonte (sin la línea recta del P08). Tecla `J`.
  - *Parte 5* ✔: **corrección gamma** en el shader (`pow 2,2`): cada color
    (texturas, cubemap, `kd`, niebla) entra en lineal y el resultado sale en
    sRGB. El cielo se ve igual con y sin ella. Con la corrección activa se
    reajustaron la luz (ambiente 0,1 / sol 0,9) y la visibilidad (`V = 10 km`,
    92,3 % en el borde del clipmap). Tecla `C`.
  - *Opcional: halo del sol* ✔: en el cielo, un disco de 2° (el real mide
    0,53° y se veía muy chico) y un resplandor alrededor de la dirección de la **luz** (sigue a
    `O`/`P`; el sol pintado del cubemap no se mueve). La bruma se aclara hacia
    el sol en el suelo lejano y en el cielo del horizonte por igual (sin
    costura). Tecla `Y`.
  - *Opcional: ciclo día/noche* (los 4 pasos ✔): el sol gira alrededor de un
    eje horizontal según la **hora** (sale a las 6:00, cenit a las 12:00, pasa
    por el sol pintado a las 16:00 y se pone a las 18:00), con un reloj (tecla
    `D`: detenido / un día en 2 min / en 30 s). Su color sale de la misma ley que
    la niebla, por canal (el aire atenúa más el azul): amarillo, naranja y rojo
    cerca del horizonte, y **apagado** debajo de él. **De noche** (paso 2), el
    cielo, la niebla y la luz ambiente bajan juntos hasta ~4 % azulado, y la luz
    es la de la **luna llena**, opuesta al sol (sale naranja, ~8 % del sol).
    **En el crepúsculo** (paso 3), alrededor de la puesta y de la salida, el
    cielo se mezcla hasta un 80 % hacia un degradé **naranja rosado → azul
    oscuro**, y la niebla hacia su horizonte con el mismo peso (sin franja).
    Tecla `A`. **De noche** (paso 4), unas 2000 **estrellas** generadas en el
    shader (una grilla 3D y una función *hash*, sin imágenes): de brillos,
    tamaños (1–2 px) y tintes distintos, aparecen con el sol entre −6° y −12°,
    giran con el sol y las nubes del cubemap las atenúan hasta un 80 %. Tecla
    `Z`. Módulo `DiaNoche`.
  - *Opcional: curvatura de la Tierra* ✔ (solo visual: el FDM sigue plano): la
    malla del terreno y el suelo continuado se curvan con la **misma esfera**,
    tangente al suelo debajo del ojo. Al subir, el **horizonte baja** (2,3° a
    5 km) y entre él y la horizontal se ve cielo; la bruma arranca en el
    horizonte real. Las cuentas (sin perder precisión en `float`, donde
    R² ≈ 4·10¹¹: multiplicando por el conjugado) están en el módulo `Curvatura`
    y en `curvatura.glsl`. Tecla `F1`: real / sin / exagerada (50 veces más
    chica, para verificar).
- **Proyecto final** — *AcroFS* (en curso, tarea por tarea; ver
  [`ProyectoFinal-Decisiones.md`](ProyectoFinal-Decisiones.md)):
  - *T4, el modelo del S-211, Parte 1* ✔: el `ResourceManager` carga el modelo
    de la cátedra (`assets/models/s211/s211-v3.obj` + `.mtl`) con la biblioteca
    **TinyOBJLoader** (la que recomendó el profesor), y `LectorOBJ` lo convierte
    en una malla por material. Las normales vienen en el archivo; la biblioteca
    corta los polígonos cóncavos con su recorte de orejas; se **duplican todas
    las caras** (menos el vidrio) para verlas de los dos lados. Test nuevo, sin
    ventana. (Primero se hizo con el `.ac` y un lector propio; se cambió al
    `.obj`: decisiones 26 a 28.)
  - *T4, Parte 2* ✔: **el S-211 en pantalla** en lugar del avión de primitivas.
    `Aircraft::init` recibe el modelo ya leído, sube sus 5 piezas y lo lleva a
    los ejes del avión con **una matriz local** `S(s)·Rx(+90°)·T(−origen)`, a su
    **largo real** (9,31 m = 0,931 u). El punto de referencia, a 0,438 del largo
    desde la nariz (la figura de la guía del P04). Cada pieza, con el material
    del archivo. La cabina queda opaca (el fuselaje está hueco debajo: decisión
    21).
  - *T4, Parte 4* ✔: la tecla `T` recorre **original, camuflaje y chapa** (los
    dos últimos con las coordenadas de textura del modelo; cambian solo la
    pintura). Se probaron seis juegos y quedaron estos tres.

---

## Requisitos

- Compilador C++ con soporte **C++17** (`g++`)
- `make`
- Librerías de desarrollo: **GLFW**, GL, X11 (`libglfw-dev`, etc. en Linux)
- **glm** (`libglm-dev`; solo encabezados) — tipos y operaciones de álgebra lineal
- GLAD está incluido en `third_party/glad` (no hace falta instalarlo)
- **stb_image** (v2.30) está incluido en `third_party/stb` (un solo encabezado;
  no hace falta instalarlo)
- **TinyOBJLoader** (v2.0.1, MIT) está incluido en `third_party/tinyobjloader` (un
  solo encabezado; lee el `.obj` y el `.mtl` del S-211; no hace falta instalarlo)

## Compilación y ejecución

```bash
make            # compila en build/ y genera bin/ogl-app (incluye dlfdm y FastNoiseLite)
./bin/ogl-app   # aeronave volando por el FDM sobre el terreno procedural
```

- `ESC` cierra.
- **Teclado**: flechas = cabeceo/alerones; `Q`/`E` = timón; `W`/`S` = potencia;
  `ESPACIO` = pausa; `F` = wireframe; `L` = colores por nivel del clipmap;
  `M` = geomorphing on/off; `N` = niebla on/off. (La tecla representa el bastón: ↑ baja la
  nariz, como en un avión real.)
- **Teclado (Práctico 08)**: `U` = imagen de prueba UV; `T` = apariencia del avión
  (original / camuflaje / chapa; cambia solo la pintura);
  `I` = filtrado del pasto (con mipmaps / sin mipmaps / "trampa"); `K` = cielo
  cubemap ↔ degradé; `G` = suelo continuado; `1` = solo el nivel fino del LOD;
  `RePág`/`AvPág` = altura sobre el terreno (para medir la banda).
- **Teclado (Práctico 09)**: `B` = luz del suelo (con luz / sin luz / normal
  constante); `D` = reloj del día (detenido / normal: un día en 2 min / rápido:
  30 s); `O`/`P` = atrasar/adelantar la hora 20 min (en la Parte 2 bajaban y
  subían el sol; a la tarde, `P` lo baja); `H` = la hora del sol pintado del
  cubemap (16:00); `V` = normales del avión como color; `R` = Phong ↔
  Blinn-Phong; `J` = color de la niebla (horizonte / gris / cielo sin niebla);
  `C` = corrección gamma (activa / apagada); `Y` = halo del sol (completo /
  solo el cielo / sin halo); `A` = tinte del crepúsculo (con / sin); `Z` =
  estrellas (con / sin); `F1` = curvatura de la Tierra (real / sin /
  exagerada x50).
- **Mouse**: botón izquierdo arrastrado = orbitar (yaw/pitch); botón derecho
  arrastrado (vertical) = acercar/alejar.
- La consola muestra versión de driver/vendor/GLSL al arrancar.
- Los errores de shaders se informan por consola (logs GLSL con tamaño dinámico).

> Los shaders se leen desde `assets/` en tiempo de ejecución: se pueden editar y
> volver a correr el programa **sin recompilar**.

## Estructura del proyecto

```
├── assets/
│   ├── shaders/            # fuentes GLSL externos (SIN #version: la agrega Shader, P09):
│   │                       #   iluminacion.glsl (código COMÚN: luz Phong + niebla exponencial + gamma) — P09
│   │                       #   curvatura.glsl  (código COMÚN de la curvatura: fondo y vertex del terreno) — P09
│   │                       #   terreno.*  (morph del LOD + curvatura + pasto + luz + niebla) — P08/P09
│   │                       #   aeronave.* (material + chapa/camuflaje + luz + niebla) — P08/P09
│   │                       #   fondo.*    (cielo cubemap/degradé con niebla en el horizonte + suelo continuado iluminado) — P08/P09
│   │                       #   solid.*    (OBSOLETOS: la versión del P07, ya no se cargan)
│   ├── textures/           # P08: suelo/ (pasto), cielo/ (cubemap), avion/ (chapa CC0),
│   │                       #      prueba/ (imagen UV) + LICENCIAS.md (avion/: chapa CC0 + camuflaje generado)
│   └── models/             # proyecto final: s211/s211-v3.obj + .mtl (el S-211 de la cátedra) + LICENCIAS.md
├── libs/
│   └── dlfdm/              # librería de dinámica de vuelo (FDM, Práctico 06)
├── src/                    # carpetas POR CAPA, las de la filmina de arquitectura (proyecto final, decisión 29)
│   ├── main.cpp            # capa de APLICACIÓN (decisión 37): ventana, game loop (paso fijo), orquesta (todavía dibuja: T9)
│   ├── sistemas/           # capa de SISTEMAS: ninguno incluye a otro
│   │   ├── CameraSystem.h/.cpp # cámara orbital: lookAt + perspective (P05)
│   │   ├── InputHandler.h/.cpp # mouse + teclado -> cámara y comandos del FDM (P05/P06)
│   │   └── escena/             # la Scene de la filmina (terreno, cielo, modelo) y sus partes
│   │       ├── Aircraft.h/.cpp     # el avión: el S-211 en la escena (mallas, matriz local, punto de referencia, pose, materiales)
│   │       ├── Terrain.h/.cpp      # terreno procedural + LOD por geometry clipmaps (P07)
│   │       ├── Skybox.h/.cpp       # fondo: cubo + cubemap + degradé + suelo continuado (P08)
│   │       ├── DiaNoche.h/.cpp     # reloj del día: el sol gira, se calienta y se apaga; la noche, la luna, el crepúsculo y las estrellas (P09, opcional)
│   │       └── Curvatura.h/.cpp    # curvatura de la Tierra: caída, horizonte, rayo contra la esfera, sin perder precisión (P09, opcional 3)
│   ├── infraestructura/    # recursos y piezas de bajo nivel que usan los sistemas
│   │   ├── ResourceManager.h/.cpp # cache de recursos (C++ puro, sin OpenGL): shaders, imágenes (P08) y modelos OBJ (final)
│   │   ├── LectorOBJ.h/.cpp    # lee un .obj + .mtl con TinyOBJLoader y duplica las caras opacas (final)
│   │   ├── Shader.h/.cpp       # dueño del programa linkeado + uniforms (DSA); P09: varios archivos por etapa
│   │   ├── Mesh.h/.cpp         # dueño del VAO/VBO/EBO (DSA 4.5, 5 atributos; re-subida de vértices e índices)
│   │   ├── Texture.h/.cpp      # dueño único de una textura (2D / cubemap / 1D, DSA, mipmaps) (P08)
│   │   └── Primitives.h/.cpp   # cube(), cylinder(), cone() (ápice por gajo, P09) y sphere() (opcional)
│   └── datos/              # estructuras compartidas: solo datos
│       ├── FlightData.h        # datos de vuelo compartidos + to_world() (P06; to_world sale en T9)
│       ├── CameraData.h        # par de matrices {view, projection} (Práctico 05)
│       ├── CameraCommand.h     # deltas de órbita {yaw, pitch, distancia}
│       ├── Iluminacion.h/.cpp  # sol + niebla de la escena: un solo lugar en la CPU (P09; el envío de uniforms pasa al Renderer en T9)
│       ├── Material.h          # {kd, ks, ns}: coeficientes de Phong de una pieza (P09)
│       ├── RenderItem.h        # item de dibujo {mesh, model, material, morph, textura, escala_uv} (P04; LOD P07; textura P08; material P09)
│       ├── MeshData.h          # tupla Vertex {position, normal, tex_coords, altura_gruesa, normal_gruesa} (glm)
│       ├── ShaderSource.h      # fuente de un programa: lista de archivos por etapa (P09)
│       └── ModeloOBJ.h         # un modelo OBJ leído: materiales del .mtl + una pieza (MeshData) por material (final)
├── tests/
│   ├── main_test_rm.cpp        # test standalone del ResourceManager
│   ├── main_test_primitives.cpp# verificación de winding por producto vectorial
│   ├── main_test_normales.cpp  # normales: borde x 2 del terreno, ápice del cono, matriz normal (P09)
│   ├── main_test_dia_noche.cpp # día/noche: recorrido, reloj, color del sol, hora como texto, noche, luna, crepúsculo y estrellas (P09)
│   ├── main_test_curvatura.cpp # curvatura: caída, horizonte, rayo contra la esfera, normal, malla = suelo continuado (P09)
│   └── main_test_obj.cpp       # lector OBJ: un modelo chico (materiales, copias al revés, errores) y el S-211 (final)
├── third_party/
│   ├── glad/               # cargador de funciones OpenGL
│   ├── FastNoiseLite/      # ruido procedural para el heightmap (Práctico 07)
│   ├── tinyobjloader/      # tiny_obj_loader.h v2.0.1 (MIT): leer el .obj y el .mtl del S-211 (proyecto final)
│   └── stb/                # stb_image.h: decodificar PNG/JPG (Práctico 08)
├── tools/
│   ├── generar_imagen_prueba_uv.py # genera la imagen de prueba asimétrica (P08)
│   └── generar_camuflaje.py        # genera el camuflaje del avión (tileable, P08)
├── Makefile                # configuración del proyecto (usa Makefile.master)
├── Clinica-Practico-01.md          # apuntes: clínica de debugging (3 roturas)
├── ResourceManager-Practico-01.md  # apuntes: diseño y funcionamiento del módulo
├── Practico02-Modulos.md          # apuntes: decisiones y cómo se sabe que está bien
├── Practico02-Consultas.md        # FAQ: offsetof, primitives, depth test, clínica, etc.
├── Practico02-Portabilidad.md     # por qué el diseño permite agregar figuras nuevas
├── Practico03-Decisiones.md       # apuntes: tupla, paramétricas, uniforms, matriz de modelo
├── Practico04-Decisiones.md       # apuntes: despiece de la aeronave, módulo Aircraft, pose
├── Practico05-Decisiones.md       # apuntes: cámara orbital, perspectiva, input por mouse
├── Practico06-Decisiones.md       # apuntes: FDM, game loop de paso fijo, teclado, to_world
├── Practico07-Decisiones.md       # apuntes: terreno procedural (heightmap, culling, ventana infinita)
├── Practico07-Consultas.md        # FAQ del terreno: mitad, esquina, template, dueño único, etc.
├── docs-clipmaps/                 # Práctico 07: Geometry-Clipmaps.md (LOD, etapas 1 y 2, niebla leve) + img/
├── Practico08-Decisiones.md       # apuntes: texturas, Texture, cielo (cubemap/degradé), suelo continuado
├── Practico08-Consultas.md        # FAQ del P08: vista sin traslación, xyww, culling, tesela, uniforms...
├── docs-p08/img/                  # capturas del P08 (cielo, prueba UV, mipmaps, banda)
├── Practico09-Pendientes.md       # qué queda para el P09 y por qué no se hizo en el P08
├── Practico09-Decisiones.md       # apuntes del P09: decisiones tomadas (1-15) + cada parte hecha
├── Practico09-Consultas.md        # FAQ del P09
├── docs-p09/img/                  # capturas del P09
├── ProyectoFinal-Decisiones.md     # apuntes del proyecto final: decisiones (1-38) + cada parte hecha
├── docs-final/img/                # capturas del proyecto final
└── Arquitectura-Proyecto.md       # arquitectura en capas (la filmina del 11-sep): qué cumple, qué falta y el plan de T9
```

> **Rutas viejas en los apuntes.** Hasta el 24-dic todos los fuentes estaban en
> `src/core/`. Desde entonces están en carpetas por capa (proyecto final,
> decisión 29: `sistemas/`, `sistemas/escena/`, `infraestructura/` y `datos/`).
> Los apuntes de los prácticos (P01 a P09) citan las rutas de entonces: por
> ejemplo, `src/core/Terrain.cpp` hoy es `src/sistemas/escena/Terrain.cpp`.

## Test del ResourceManager

El enunciado pide un programa de prueba que demuestre el cacheo, compilable en
forma aislada (sin OpenGL). Desde el Práctico 08 necesita también el encabezado
de stb_image, y desde el proyecto final, el lector OBJ y TinyOBJLoader
(`ResourceManager` los usa para cargar modelos):

```bash
g++ -std=c++17 -Wall -Wextra -I./src -I./third_party/stb -I./third_party/tinyobjloader \
    src/infraestructura/ResourceManager.cpp src/infraestructura/LectorOBJ.cpp tests/main_test_rm.cpp -o build/test_rm && ./build/test_rm
```

Demuestra: carga desde disco, caché (segundo pedido no relee), aviso ante clave
repetida con otros archivos, excepciones ante archivo faltante o clave inexistente,
y comportamiento de `clear()`. **Práctico 08:** carga de imágenes en RGBA, caché
de imágenes, **volteo vertical** (la fila 0 con flip es la última sin flip),
aviso ante la misma clave con otro flip, `unload_image` y error ante una imagen
inexistente. **Práctico 09:** listas de archivos por etapa: código común y propio
en orden, cada texto terminado en `\n`, la misma clave con otro orden da un aviso,
y una lista vacía lanza una excepción.

## Módulo ResourceManager (Práctico 01 — Parte 2)

Cache de recursos en **C++ puro** (sin llamadas a OpenGL). Hoy administra fuentes
de shaders; su forma (*struct por tipo de recurso + load_\* + get_\* + mapa*) fue
elegida para ampliarlo más adelante con texturas y modelos.

Decisiones tomadas (documentadas también en el header):

| Situación | Comportamiento |
|---|---|
| Archivo/carpeta faltante | Excepción `std::runtime_error` con mensaje claro |
| Clave ya cargada, mismos archivos | Devuelve el caché sin leer disco |
| Clave ya cargada, archivos distintos | Warning por stderr; gana el caché |
| Retorno | Referencia `const` (inválida tras `clear()`) |

Ver `ResourceManager-Practico-01.md` para el detalle completo.

## Módulos de la malla (Práctico 02)

El triángulo del Práctico 01 se reemplaza por un cubo indexado, repartido en
módulos que **poseen** sus recursos de OpenGL:

| Módulo | Posee | Contrato |
|---|---|---|
| `Mesh` | VAO, VBO, EBO | `load(MeshData)` arma el VAO (2 atributos entrelazados, EBO por ranura dedicada); `count()` = cantidad de índices |
| `Shader` | programa linkeado | `compile_from_source(vs, fs)` compila+linkea; `bool` + log del driver, objeto vacío si falla |
| `primitives` | (no posee nada) | `cube(sx, sy, sz)` genera 24 vértices/36 índices con color plano por cara, en antihorario desde afuera |
| `ResourceManager` | strings en caché | lee los fuentes del disco; no compila |

Cada interfaz documenta sus decisiones en el header (copia borrada, mover deja el
origen en cero, `clear()` repetible, `offsetof` para los atributos, cubo centrado
con colores fijos, etc.). Ver `Practico02-Modulos.md`.

## Primitivas paramétricas y matriz de modelo (Práctico 03)

Cambios sobre los módulos del Práctico 02:

| Pieza | Cambio |
|---|---|
| `MeshData.h` | `Vertex` pasa a `{position, normal, tex_coords}` (glm); **sale el color** |
| `Mesh` | `load()` arma **3 atributos** (0=posición, 1=normal, 2=UV) con `offsetof` |
| `primitives` | se agregan `cylinder(radio, largo, gajos, anillos)`, `cone(radio, conicidad, gajos, anillos)` y `sphere(radio, gajos, anillos)` (opcional de la guía) — generación paramétrica, eje Y, ángulos en radianes, N+1 vértices por anillo, solo lateral |
| `Shader` | se agregan `set_uniform` (`mat4`/`vec3`/`float`) con DSA y `loc()` para cachear la ubicación |
| shaders | 3 atributos de entrada + uniforms `uModel`, `uAjuste`, `uColor` |
| `main.cpp` | escena con 4 piezas, cada una con su matriz de modelo (glm) y su color (uniform) |

El color deja de ser un dato por vértice y viaja como **uniform** (un valor por
objeto); la normal y las UV se calculan y guardan aunque todavía no se usen
(las consumen la iluminación y las texturas, más adelante). Ver
`Practico03-Decisiones.md`.

### Test de las primitivas

Verificación por cálculo del orden de los índices (sin dibujar nada): el
producto vectorial `(B−A)×(C−A)` de cada triángulo debe apuntar al mismo lado
que la normal de sus vértices.

```bash
g++ -std=c++17 -Wall -Wextra -I./src src/infraestructura/Primitives.cpp \
    tests/main_test_primitives.cpp -o build/test_primitives && ./build/test_primitives
```

### Test de las normales del terreno (Práctico 09)

Verificación por cálculo de las normales (sin OpenGL):
- `generar_malla_terreno`: en un plano inclinado la normal del **borde** tiene
  que ser igual a la del interior (corrección del borde × 2), y en un relieve
  todas las normales tienen que ser unitarias y apuntar hacia arriba (`z > 0`).
  Con la fórmula vieja el test falla (error 0,24 en el borde).
- El **cono** (Parte 3): todas las normales, también las del ápice, son las del
  lateral. Con el ápice único del P03 el test falla.
- La **matriz normal** (Parte 3): en el cono unitario estirado de la nariz, la
  normal con `G = (M⁻¹)ᵀ` es perpendicular a la superficie (error 0°); con `M`
  se equivoca 41,5°.

```bash
g++ -std=c++17 -Wall -Wextra -I./src -I./third_party/FastNoiseLite \
    src/infraestructura/Primitives.cpp tests/main_test_normales.cpp -o build/test_normales && ./build/test_normales
```

`tests/main_test_dia_noche.cpp` (Práctico 09, opcional día/noche) verifica el
reloj del día sin abrir una ventana: el **recorrido** (sale en el horizonte
opuesto al sol pintado, pasa por el cenit, por el pintado a las 16:00 y se pone
de su lado; la dirección es unitaria y perpendicular al eje a toda hora), el
**reloj** (detenido, 3°/s y 12°/s; O/P dan la vuelta), el **color** (masa de
aire 1 en el cenit y ~40 en el horizonte; el azul cae más que el rojo; apagado
debajo del horizonte), la hora como texto y la **noche** (el brillo del cielo:
1 de día, ~4 % azulado de noche, sin saltos; la luna opuesta al sol, ~8 % y
azulada, que reemplaza al sol con las dos luces en 0) y el **crepúsculo** (el
peso de la mezcla: 0 de día y de noche, 0,8 entre la puesta y −4°, sin saltos
e igual al amanecer) y las **estrellas** (el peso: 0 hasta −6°, 1 desde −12°,
sin saltos; y el giro al revés del cielo: el sol cae siempre en el mismo punto
del mapa de estrellas). 61 verificaciones.

```bash
g++ -std=c++17 -Wall -Wextra -I./src src/sistemas/escena/DiaNoche.cpp tests/main_test_dia_noche.cpp \
    -o build/test_dia_noche && ./build/test_dia_noche
```

`tests/main_test_curvatura.cpp` (Práctico 09, opcional curvatura de la Tierra)
verifica las cuentas sin abrir una ventana: los **modos** de `F1`, la **caída**
de la malla (0 debajo del ojo, 51 m en el borde del clipmap), el **horizonte**
(1,0° a 1 km, 2,3° a 5 km, 3,2° a 10 km, y su seno es justo donde el rayo
empieza a tocar el suelo), el **rayo** contra la esfera (toca debajo del
horizonte real y no encima; el punto está sobre la esfera), la **normal**
inclinada y que la malla y el suelo continuado **coinciden** (el vértice que
baja queda sobre la esfera y el rayo hacia él lo toca ahí mismo). Compara con
números contra las fórmulas "del libro" en `float`: la caída se equivoca 18 cm
y, volando a 5 m del suelo, la distancia al suelo, 1,6 a 2,9 %. 30
verificaciones.

```bash
g++ -std=c++17 -Wall -Wextra -I./src src/sistemas/escena/Curvatura.cpp tests/main_test_curvatura.cpp \
    -o build/test_curvatura && ./build/test_curvatura
```

### Test del lector OBJ (proyecto final)

`tests/main_test_obj.cpp` prueba el lector sin abrir una ventana. Primero, con un
modelo chico escrito en el mismo test (un cuadrado de pintura y un triángulo de
vidrio): los materiales del `.mtl`, una pieza por material, las normales y las
(u, v) del archivo, la **copia al revés** de las caras opacas (sí en la pintura,
no en el vidrio), la línea ignorada, un triángulo sin normales (se calcula la de
la cara) y los **errores** (un índice fuera de rango, un modelo vacío, un archivo
que no existe). Después, el **S-211**: 5 materiales, 5 piezas, 5310 triángulos
del archivo y 10 242 con las copias, la caja del modelo, las normales unitarias y,
en cada pieza opaca, la suma de las normales geométricas da cero (cada cara tiene
su copia). 27 verificaciones.

```bash
g++ -std=c++17 -Wall -Wextra -I./src -I./third_party/stb -I./third_party/tinyobjloader \
    src/infraestructura/ResourceManager.cpp src/infraestructura/LectorOBJ.cpp tests/main_test_obj.cpp -o build/test_obj && ./build/test_obj
```

## Armado de la aeronave (Práctico 04)

> **Desde el proyecto final** el avión es el modelo poligonal del S-211 (ver
> [`ProyectoFinal-Decisiones.md`](ProyectoFinal-Decisiones.md), T4, Parte 2): el
> armado de primitivas de esta sección es la historia del P04 al P09. La pose
> (`update`) y `collect()` siguen siendo los de acá.

La escena del Práctico 03 se reemplaza por **un solo modelo**: la aeronave,
compuesta por varias primitivas y encapsulada en el módulo `Aircraft`.

| Pieza | Cambio |
|---|---|
| `RenderItem.h` (nuevo) | `{const Mesh* mesh, glm::mat4 model, glm::vec3 color}` — lo único que se necesita para dibujar una pieza ya transformada |
| `Aircraft.h/.cpp` (nuevo) | dueño de las mallas y las matrices: `init()` arma piezas y matrices locales UNA vez; `update(pos, angulos)` recalcula solo la pose; `collect(items)` entrega la lista lista para dibujar |
| `main.cpp` | por cuadro: `update()` (cabeceo oscilante de verificación) → `collect()` → dibujar cada item con `uModel = vista · item.model` |

- Sistema del modelo: origen en la **nariz**, X+ hacia la cola, Y+ ala derecha,
  Z+ arriba; medidas relativas al largo del fuselaje (L = 1).
- Despiece: nariz (cono), fuselaje (cilindro), cola (cono), ala izquierda y
  derecha (placas), estabilizador horizontal y deriva (placas): **7 piezas con
  4 mallas distintas** (las cuatro placas comparten la malla del cubo; el ala
  derecha es la misma malla trasladada, sin escalado negativo). *(Desde el P09,
  Parte 3, son 3 mallas: la nariz y la cola comparten un cono unitario estirado
  con `S(r, h, r)`, para que se vea el error de transformar la normal con `M`.)*
- Pose: `Mpose = T(pos) · R(ángulos) · T(−ref)`, con el punto de referencia a
  **0.438·Lf** desde la nariz (posición de la imagen de la guía); cada pieza
  se dibuja con `Mpose · Mlocal`.
- Verificación: cabeceo oscilante (`20° · sin(t·0.75)`) — todas las piezas
  giran juntas alrededor del centro de gravedad. Ver `Practico04-Decisiones.md`.

## Cámara en la escena (Práctico 05)

La "caja negra" `uAjuste` se reemplaza por **vista** y **proyección** en
perspectiva, y se agrega una cámara orbital controlable con el mouse.

| Pieza | Cambio |
|---|---|
| `solid.vs` | `uAjuste` se parte en `uView` + `uProjection`: `gl_Position = uProjection · uView · uModel · v` |
| `CameraData.h` (nuevo) | `{glm::mat4 view, projection}` — lo único que sale del módulo de cámara |
| `CameraCommand.h` (nuevo) | deltas de órbita `{yaw_delta, pitch_delta, dist_delta}` |
| `CameraSystem.h/.cpp` (nuevo) | cámara orbital (yaw/pitch/distancia), `glm::lookAt` + `glm::perspective`; `set_viewport()` recalcula la proyección |
| `InputHandler.h/.cpp` (nuevo) | mouse por polling → traduce píxeles a radianes → `CameraCommand` |
| `main.cpp` | por cuadro: `input.update()` → `camara.update()` → dibujar; callback de resize → `set_viewport` |

- Proyección en **perspectiva**: `glm::perspective(45°, aspect, 0.1, 100)`;
  la cuarta fila queda en `(0,0,−1,0)` (`w = −z`), así los objetos lejanos se
  achican (antes, con `uAjuste`, no había división por w).
- Cámara orbital: el eje polar de la órbita es **Z** (la vertical de la
  escena); `pitch` acotado a ±81°, distancia a [2, 40]; el `up` es `(0,0,1)`.
- Mouse: botón izquierdo = orbitar, botón derecho (vertical) = zoom.
- La proyección se recalcula al redimensionar (callback con `glfwSetWindowUserPointer`).
  Ver `Practico05-Decisiones.md`.

## FDM, game loop e input (Práctico 06)

La escena ahora la mueve un **modelo de dinámica de vuelo** (`dlfdm`), con un
**game loop de paso fijo** y control por **teclado**.

| Pieza | Cambio |
|---|---|
| `libs/dlfdm` (nuevo) | librería del FDM (se integra con su `dlfdm.mk`, como glad) |
| `FlightData.h` (nuevo) | datos de vuelo compartidos (posición de escena + φ/θ/ψ) y `to_world()` (NED → escena) |
| `Aircraft` | `update(FlightData)` compone la pose con los ejes/sentidos adaptados al FDM |
| `InputHandler` | se amplía con **teclado**: los 4 mandos por polling con rampas + `controls()`/`set_controls()`; el mouse sigue dando el `CameraCommand` |
| `main.cpp` | game loop con **acumulador** (paso fijo `dt=1/120`, tope 0.25 s), FDM, `to_world()`, callbacks de pausa/wireframe |

- **Game loop**: `frame_dt` se acumula (con tope) y se consume a pasos enteros
  de `dt`; el resto queda para el cuadro siguiente (`simulado + acc = reloj`).
- **FDM**: `fdm.update()` adentro del while de paso fijo; `getState()` una vez
  por cuadro. Arranca desde el **trim** (estado + comandos) a 5000 m / 150 m/s.
- **`to_world()`**: NED → escena (`x=−norte, y=este, z=−abajo`); la actitud se
  compone con `T·Rz(−ψ)·Ry(θ)·R_{eje nariz}(φ)` (verificado: θ>0 sube la nariz,
  φ>0 baja el ala derecha, ψ>0 gira a la derecha).
- **Controles**: flechas = cabeceo/alerones, Q/E = timón, W/S = potencia,
  ESPACIO = pausa, F = wireframe. La tecla representa el bastón (convención
  registrada). Ver `Practico06-Decisiones.md`.

## Terreno procedural (Práctico 07)

Se agrega el **terreno** por el cual moverse: una malla poligonal con relieve
generada a partir de un *heightmap* de ruido procedural.

| Pieza | Cambio |
|---|---|
| `third_party/FastNoiseLite` (nuevo) | header del ruido procedural (Perlin + octavas) para el heightmap |
| `Terrain.h/.cpp` (nuevo) | módulo del terreno: `generar_malla_terreno()` (función libre), `Alturas` (fuente desacoplada) y la clase `Terrain` con la ventana infinita |
| `main.cpp` | crea el terreno, activa **`GL_CULL_FACE`**, lo dibuja relativo al avión y le pasa la posición del FDM |

- **Malla indexada** de N×N celdas (N+1 vértices por lado): N=200 → 40.401
  vértices y 80.000 triángulos (4 mallas y 7 piezas del avión vs 1 malla del
  terreno).
- **Normales** por diferencias centradas (para la iluminación, Unidad IX).
- **Eliminación de superficies ocultas**: `GL_DEPTH_TEST` + `GL_CULL_FACE`
  (recorte de cara trasera por *winding*). La escena es **Z-arriba**, así que el
  orden de índices se invirtió respecto de la guía (que usa Y-arriba) para que
  las caras miren hacia +Z.
- **Escala** (decisión): 1 unidad de escena = 10 m; terreno de 5 km. El terreno
  está a una **altitud fija** (no sigue al avión en vertical), a ~15 u (~150 m)
  por debajo de la altitud de trim: el avión vuela **bajo** y, con el elevador,
  puede descender hasta tocarlo.
- **Terreno infinito** (opcional): la malla es una ventana que sigue al avión a
  saltos de celda (solo se recalculan las alturas). **Modo alambre** con `F`.
  Ver `Practico07-Decisiones.md`.

## Niveles de detalle: geometry clipmaps (Práctico 07) + niebla (mejora leve)

El terreno pasa de **una** ventana uniforme (5 km, paso 25 m) a un **geometry
clipmap**: varias grillas regulares **anidadas** y centradas en el avión, con
detalle fino cerca y grueso lejos (material: diapositiva de clase, paper de
Losasso & Hoppe 2004 y GPU Gems 2 cap. 2).

| Pieza | Cambio |
|---|---|
| `Terrain.h/.cpp` | la clase guarda un `std::vector<Nivel>` (paso, centro, hueco, `Mesh`, `MeshData`, modelo); `collect` entrega **un `RenderItem` por nivel**; calcula `z_c` y los triángulos de área cero |
| `Terrain(...)` | nuevo argumento `niveles`: `Terrain(128, 2.5, 5, 20, altura, 1337, 0.005)`; `N` = celdas por nivel (múltiplo de 4), `paso` = el del nivel fino |
| `Mesh.h/.cpp` | `actualizar_indices()` (re-sube el EBO al correrse el hueco) y atributo **location 3** |
| `MeshData.h` | `Vertex::altura_gruesa` (la `z_c` del paper) |
| `RenderItem.h` | campo `morph` → uniform `uMorph = (paso, N/2, w)`; 0 = sin morph |
| `solid.vs` | geomorphing `z' = mix(z, z_c, α)` y distancia a la cámara (`vDistancia`) |
| `solid.fs` | niebla lineal `mix(uColor, cielo, f)` |
| `main.cpp` | uniforms `uMorph` y de niebla, color de cielo único (`kCielo`), teclas L/M/N |

- **Etapa 1**: 5 niveles de 128×128 celdas, paso 2.5·2^l u. Cada nivel sigue al
  avión a saltos de 2·paso_l (alineación: su borde cae sobre vértices del nivel
  siguiente) y el nivel grueso no dibuja el hueco que cubre el fino → anillos.
  ~131.000 triángulos para 51 km de lado (antes 80.000 para 5 km). Solo se
  recalcula el nivel que se movió.
- **Etapa 2**: **geomorphing** (cerca del borde exterior el nivel fino toma la
  forma del grueso, α en el vertex shader; ancho w = N/10) + **triángulos de
  área cero** en el borde → sin grietas (T-junctions) ni *popping*.
- **Niebla** (mejora leve; el tema es del **Práctico 09**, donde se va a
  mejorar): lineal de 300 u (3 km) a 1800 u (18 km), del mismo color que el
  fondo; oculta el borde del terreno y el plano `far`.
- Verificación: `L` (anillos de colores), `F` (malla), `M` (con/sin morph:
  aparecen/desaparecen las grietas), `N` (con/sin niebla: aparece el borde).
  Ver [`docs-clipmaps/Geometry-Clipmaps.md`](docs-clipmaps/Geometry-Clipmaps.md).

> **Build**: el `Makefile` no recompila al cambiar un encabezado → tras editar un
> `.h` hay que hacer **`make clean && make`**.

## Texturas y cielo (Práctico 08)

| Pieza | Cambio |
|---|---|
| `third_party/stb` (nuevo) | `stb_image.h` v2.30: decodifica PNG/JPG; `STB_IMAGE_IMPLEMENTATION` solo en `ResourceManager.cpp` |
| `ResourceManager` | `ImageData` (siempre RGBA) + `load_image(key, file, flip)` / `get_image` / `unload_image`; flip fijado en **cada** carga (estado global de stb) |
| `Texture.h/.cpp` (nuevo) | dueño único (mismas reglas que `Mesh`); 4 etapas en DSA; `load_2d` (mipmaps `⌊log₂⌋+1`), `load_cubemap`, `load_1d`; muestreo **cambiable** (`set_muestreo`) |
| `RenderItem` | `const Texture* textura` (no dueño; `nullptr` = color plano) + `escala_uv` |
| `Terrain` | `(u, v)` = posición en el **mundo** módulo 5120 u (continua entre niveles del LOD y con el fondo) |
| `Aircraft` | `AparienciaAvion` (tecla `T`): **camuflaje** (textura generada, tileable, con detalle de chapa), **metal gris** (chapa CC0 que tiñe un gris) o colores del P04; `U` = imagen de prueba. *(Con el S-211, la `T` es original / camuflaje / chapa: proyecto final, decisión 25.)* |
| `Skybox.h/.cpp` (nuevo) | cubo + cubemap + degradé 1D + suelo continuado; vista sin traslación; método (b) `z = w` + `GL_LEQUAL`; sin recorte de caras |
| Shaders | `terreno.*`, `aeronave.*` y `fondo.*` (un programa por tipo de objeto); `solid.*` quedan obsoletos |
| `main.cpp` | carga de imágenes/texturas (y su liberación de la CPU), dos listas de dibujo, fondo al último, teclas U/T/I/K/G/1/RePág/AvPág |

- **Tesela del pasto:** 50 m (1024 teselas sobre el clipmap de 51,2 km).
- **Escena Z-arriba:** el cubemap se lee con la dirección rotada `(x, z, −y)`. El suelo continuado usa el plano `z = altura del terreno`.
- **Datos calculados del cubemap:** el color del horizonte (es el color de la niebla) y la dirección del sol pintado (≈ 30° de elevación, para el P09).
- **Banda de la altitud:** con el LOD empieza a notarse a ~700 m sobre el terreno; con solo el nivel fino, desde el vuelo normal. El suelo continuado la tapa a cualquier altura.

Ver [`Practico08-Decisiones.md`](Practico08-Decisiones.md) y [`Practico08-Consultas.md`](Practico08-Consultas.md). Lo que queda para el Práctico 09 está en [`Practico09-Pendientes.md`](Practico09-Pendientes.md).

## Iluminación y niebla (Práctico 09)

Se hace **parte por parte**. Hecho hasta ahora:

| Pieza | Cambio |
|---|---|
| `assets/shaders/iluminacion.glsl` (nuevo) | Código **común** a los tres fragment shaders: uniforms de la escena (sol, ojo, niebla), `struct Material`, `iluminar()` (Phong, direccional) y `aplicar_niebla(color, P)`. |
| `ShaderSource.h` (nuevo) | Una lista de archivos por etapa (rutas + textos). |
| `ResourceManager` | `load_shader_source(key, {vs...}, {fs...})`: un texto por archivo, en orden. |
| `Shader` | `compile_from_source(ShaderSource)`: `#version` + `#line 1 N` + cada archivo; el error dice `archivo:línea`. `loc(nombre, false)` busca sin aviso. |
| `Iluminacion.h/.cpp` (nuevo) | El struct `Iluminacion` (una instancia, `luz`, en `main`) + buscar/enviar sus uniforms por programa, en cada cuadro. |
| Shaders | Sin `#version` (la agrega `Shader`); la niebla ya no está repetida; los vertex mandan `vPosMundo`. |
| **Parte 2:** `iluminacion.glsl` | `iluminar_suelo(P, N, kd)`: el material del suelo (`kd` = textura, `ks` = 0) escrito **una vez** para la malla y el suelo continuado, y el modo de la tecla `B` (`uModoSuelo`). |
| **Parte 2:** `terreno.vs/.fs`, `fondo.fs` | La malla se ilumina con la normal en mundo (`vNormalMundo`; sin matriz normal: el modelo del terreno es solo una traslación). El suelo continuado, con la normal del plano (0, 0, 1). |
| **Parte 2:** `Terrain`, `Vertex`, `Mesh` | Grilla de alturas con **margen** de 2 nodos: diferencias centrales en todos los vértices. Atributo nuevo `normal_gruesa` (location 4): `terreno.vs` mezcla la normal con el **mismo α** del morph. En `generar_malla_terreno`, borde × 2. |
| **Parte 2:** `main.cpp`, `Iluminacion` | Sol con la orientación del pintado y elevación elegida (`sol_con_elevacion`; desde el día/noche lo reemplaza `DiaNoche`); teclas `B`, `O`/`P`, `H`. |
| **Parte 3:** `Material.h` (nuevo), `RenderItem` | `Material {kd, ks, ns}` en lugar del color. En `aeronave.fs` es un uniform de tipo struct (`uMaterial.kd`, ...). |
| **Parte 3:** `aeronave.vs/.fs`, `main.cpp` | Normal en mundo con la **matriz normal** `(M⁻¹)ᵀ`, calculada en la CPU por pieza (`set_uniform(mat3)`). Luz con `iluminar()`; `kd` × textura. Teclas `V`, `X`, `R`. |
| **Parte 3:** `Aircraft`, `Primitives` | Brillo (`ks`, `ns`) por apariencia. Nariz y cola: **un cono unitario** estirado con `S(r, h, r)` (3 mallas). Ápice del cono: **un vértice por gajo**. |
| **Parte 3:** `iluminacion.glsl`, `Iluminacion` | Blinn-Phong como alternativa (`uBlinnPhong`): `(N·H)^(4·ns)`. |
| **Parte 4:** `iluminacion.glsl`, `Iluminacion` | Niebla **exponencial** con la visibilidad `uVisibilidad` (`V = 6 km`; 10 km desde la Parte 5), en lugar de la lineal (inicio y fin). |
| **Parte 4:** `fondo.fs`, `Skybox`, `main.cpp` | El cielo se mezcla con la niebla en los primeros 5,7° (`1 − smoothstep(0, 0.10, d.z)`). Tecla `J`. Informes de la niebla en el borde del clipmap y del suelo más cercano según la altura. |
| **Parte 5:** `iluminacion.glsl`, los tres `.fs` | `a_lineal()` / `a_srgb()` (`pow 2,2`, uniform `uGamma`): cada color entra en lineal y el resultado sale en sRGB, después de la niebla. Las normales como color no se convierten. |
| **Parte 5:** `main.cpp`, `Iluminacion` | El color de la niebla se pasa a lineal en la CPU. Tecla `C`. Reajuste con la corrección activa: ambiente 0,1 / sol 0,9 y `V = 10 km`. |
| **Opcional (halo):** `fondo.fs` | `con_halo_sol(cielo, d)`: disco de 2° + corona + aureola alrededor de `uSolDir`, en lineal y según `uSolColor`. El resplandor se suma; el disco tapa al cielo con el tono del sol (día/noche). |
| **Opcional (halo):** `iluminacion.glsl`, `Iluminacion`, `main.cpp` | `color_niebla(dir)`: la bruma se aclara hacia el sol; la usan `aplicar_niebla()` y el cielo del horizonte. Uniform `uHalo`, tecla `Y`. |
| **Opcional (día/noche, paso 1):** `DiaNoche.h/.cpp` (nuevo), `main.cpp` | El reloj del día: la hora como ángulo, el sol que gira alrededor de un eje horizontal (`glm::rotate`) y su color (`0,9 · e^(−τ·(masa − 1))` por canal, apagado debajo del horizonte). Teclas `D`, `O`/`P` (la hora) y `H`; la hora en el título. Se borró `sol_con_elevacion()`. |
| **Opcional (día/noche, paso 2):** `DiaNoche`, `Iluminacion`, `main.cpp`, `fondo.fs` | La noche: `brillo_cielo()` (1 de día, ~4 % azulado desde −12°) multiplica al cielo (`uBrilloCielo`, en `fondo.fs`), a la niebla y al ambiente (en `main`). De noche la luz directa es la **luna llena**, opuesta al sol (`luz_directa()`): la misma luz direccional, ~8 % y azulada; el halo la dibuja. |
| **Opcional (día/noche, paso 3):** `DiaNoche`, `Skybox`, `Iluminacion`, `main.cpp`, `fondo.fs` | El crepúsculo: `peso_crepusculo()` (0 desde 10°, 0,8 de 0° a −4°, 0 desde −12°). El `Skybox` arma un segundo degradé 1D (naranja rosado → azul oscuro, con `armar_degrade`, la misma función que el del P08); `fondo.fs` mezcla el cielo hacia él (`uCrepusculo`) antes del brillo, y `main` mezcla la niebla hacia su horizonte con el mismo peso. Tecla `A`. |
| **Opcional (día/noche, paso 4):** `DiaNoche`, `Iluminacion`, `iluminacion.glsl`, `main.cpp`, `fondo.fs` | Las estrellas: `peso_estrellas()` (0 hasta −6°, 1 desde −12°) y `giro_estrellas()` (el giro del sol al revés, para que giren con él) van a `uEstrellas` y `uGiroEstrellas`. `fondo.fs` las genera con `estrellas(d, cubo)`: una grilla 3D de celdas de 1,43° y el *hash* PCG3D (~2000, brillo `u⁴`, gaussiana de 1–2 px, tinte azulado o amarillento), atenuadas por las nubes según `B − R` del cubemap (hasta 80 %). Se suman después del brillo y antes del halo y la niebla. Tecla `Z`. |
| **Opcional (curvatura de la Tierra):** `Curvatura` (nuevo), `curvatura.glsl` (nuevo), `fondo.fs`, `terreno.vs`, `Iluminacion`, `main.cpp` | La misma esfera, tangente al suelo debajo del ojo, para la malla (cada vértice baja `caida(r)` y su normal se inclina) y para el suelo continuado (el rayo choca con la esfera). Entre el horizonte real y la horizontal, cielo (el del horizonte, fundido con su promedio); la bruma y las estrellas llegan hasta el horizonte real; el borde, suavizado. Fórmulas estables en `float` (con el conjugado). Uniform `uRadioTierra`, tecla `F1`. |

- **Parte 1 = reorganización:** la imagen sale igual que en el P08 (verificado con capturas). La niebla sigue siendo lineal hasta la Parte 4.
- **Parte 2 = el terreno iluminado:** verificado con los tres modos de `B` desde la misma cámara, el sol bajo y alto, el brillo igual a los dos lados del borde malla/suelo continuado y la normal como color en el borde de los anillos (con capturas en `docs-p09/img/`).
- **Parte 3 = el avión iluminado:** verificado con las normales como color (`V`), la comparación `M` / matriz normal (`X`: cambian solo la nariz y la cola), los reflejos de las tres apariencias, Phong contra Blinn-Phong (`R`) y el avión alabeado.
- **Parte 4 = la niebla exponencial:** verificado con la niebla gris (aparece la franja), el cielo sin niebla (vuelve la línea del P08), el borde del clipmap con y sin niebla, y el contraste del terreno medido a varias alturas.
- **Parte 5 = la corrección gamma:** verificado con la misma vista con y sin `C` (el cielo sale igual: diferencia media 0,04 sobre 255), el avión con sus tres apariencias, y las dos fallas de la guía provocadas a propósito en una copia de los shaders (cielo lavado, franja en el horizonte). El ambiente y la visibilidad se eligieron midiendo varias opciones sobre el mismo cuadro.
- **Opcional: halo del sol:** verificado sobre el degradé (disco de ~29 px medido), con el sol bajo (dos soles con `O`/`P`; sin costura en el horizonte con los tres modos de `Y`), con `J` en gris (la franja sigue apareciendo) y en la vista normal (de espaldas al sol no cambia nada).
- **Opcional: curvatura de la Tierra:** verificado con el test (30 de 30); a 5 km sin niebla (el suelo termina 30 px más abajo que con la Tierra plana: 2,3°), con la Tierra exagerada y los colores por nivel (la malla empalma con el suelo continuado sin escalón ni borde de luz: 2,8 niveles de diferencia), con niebla (hasta 9 niveles: es sutil), el sol de las 18:00 visible en la franja de cielo y a 200 m (la vista casi no cambia).
- **Opcional: día/noche, paso 4:** verificado con el test (61 de 61), la noche con y sin `Z` (80 estrellas visibles en la vista, 941 píxeles distintos), la aparición de 18:20 a 19:00, el cielo girado a las 21:00, las nubes que las atenúan, la luna que las tapa, el degradé (`K`, las mismas estrellas en los mismos lugares) y un zoom de los tamaños (1–2 px) y los tintes.
- **Opcional: día/noche, paso 3:** verificado con el test (55 de 55), el atardecer de a 20 minutos con y sin `A` (el horizonte medido coincide con la cuenta de la niebla: sin franja), el lado opuesto al sol, el cenit (azul oscuro) y el degradé (`K`).
- **Opcional: día/noche, paso 2:** verificado con el test (49 de 49), el anochecer de a 20 minutos del lado del sol pintado (cielo, niebla y terreno bajan juntos, sin franja, hasta el azul marino de las 19:00), la luna del otro lado (sale naranja a las 18:20, blanca a las 19:00, celeste a las 21:00), el reflejo de la luna en el avión de metal, el contraste del relieve de noche y las teclas `C`, `J` e `Y` de noche.
- **Opcional: día/noche, paso 1:** verificado con el test (36 de 36), el atardecer de a 20 minutos (el disco pasa de blanco a amarillo y naranja, y se esconde detrás de las lomas), el terreno y el avión de espaldas al sol (oliva y naranja con el sol bajo; de noche, solo la luz ambiente y nada desde abajo), el reloj con y sin pausa y la imagen de arranque (difiere 0,1 a 0,5 niveles de la del halo).
- **Arreglo:** un shader que no compila ya no hace caer el programa (se lanza una excepción en vez de cerrar la ventana antes de destruir los `Shader`).

Ver [`Practico09-Decisiones.md`](Practico09-Decisiones.md) y [`Practico09-Consultas.md`](Practico09-Consultas.md).

## Documentación de los prácticos

- [`ProyectoFinal-Decisiones.md`](ProyectoFinal-Decisiones.md) — proyecto final:
  el material de clase que se usa, el estado de cada tarea, las decisiones (11
  antes de implementar, 4 de la Parte 1 del S-211, 1 sobre el *normal mapping*,
  que no se hace, 3 de la Parte 2, 1 que sacó la tecla `X`, 1 que dejó la cabina
  opaca, 4 de la Parte 4 y 3 de la migración al `.obj`) y cada parte hecha (T4,
  Parte 1: el lector, primero del `.ac` y después del `.obj` con TinyOBJLoader;
  Parte 2: el S-211 en pantalla, la matriz local, el punto de referencia y los
  materiales del archivo; Parte 4: las apariencias).
- [`Arquitectura-Proyecto.md`](Arquitectura-Proyecto.md) — arquitectura en capas
  del proyecto (aplicación / sistemas / datos), destino del simulador.
- [`Practico09-Decisiones.md`](Practico09-Decisiones.md) — iluminación y niebla:
  las 47 decisiones de diseño (15 antes de implementar, 2 al empezar la Parte 3,
  2 en la Parte 5, 5 del halo del sol, 7 del día/noche, 3 del crepúsculo, 7 de
  las estrellas y 6 de la curvatura) y cada parte hecha
  (Parte 1: código GLSL común, `#version` y `#line`, struct `Iluminacion`;
  Parte 2: el terreno iluminado, material del suelo, normales del clipmap;
  Parte 3: el avión iluminado, material, matriz normal, ápice del cono;
  Parte 4: niebla exponencial, visibilidad elegida, niebla en el cielo;
  Parte 5: corrección gamma, qué se convierte, reajuste de la luz y la niebla;
  opcional 1: halo del sol, los dos soles, la bruma hacia el sol;
  opcional 2: día/noche, la hora como ángulo, el color del sol por el aire, la
  noche y la luna, el crepúsculo y las estrellas; opcional 3: la curvatura de
  la Tierra, el horizonte que baja, el "conjugado" para no perder precisión, la
  malla y el suelo continuado con la misma esfera).
- [`Practico09-Consultas.md`](Practico09-Consultas.md) — FAQ del P09.
- [`Practico08-Decisiones.md`](Practico08-Decisiones.md) — texturas y cielo:
  `ImageData`/`load_image` (flip, RGBA, `unload_image`), módulo `Texture` (4 etapas
  DSA, mipmaps, la trampa), `(u, v)` del terreno en coordenadas de mundo, imagen de
  prueba asimétrica, chapa del avión, `Skybox` (cubemap, vista sin traslación,
  método `z = w`, Z-arriba), degradé 1D, problema de la altitud (medido) y suelo
  continuado, con capturas.
- [`Practico08-Consultas.md`](Practico08-Consultas.md) — FAQ del P08: por qué se
  quita la traslación, `xyww` + `GL_LEQUAL`, culling del cubo, LOD vs suelo
  continuado, tesela, `uniform`/`binding`, `GL_RGBA8`, día/noche, arena, imagen de
  prueba, y las "cuestiones a pensar" de la guía.
- [`Practico09-Pendientes.md`](Practico09-Pendientes.md) — qué quedó preparado para
  el Práctico 09 y qué se dejó para él (código GLSL común, Phong, niebla
  exponencial, gamma, día/noche) y por qué.
- [`docs-clipmaps/Geometry-Clipmaps.md`](docs-clipmaps/Geometry-Clipmaps.md) —
  Práctico 07 (LOD): geometry clipmaps explicados con las figuras del paper (regiones,
  anillos, transición), implementación de las etapas 1 y 2, niebla (mejora leve), FAQ del
  código (alineación, `uMorph`, `mix`, `RenderItem`, etc.) y cómo probar cada cosa.
- [`Practico07-Decisiones.md`](Practico07-Decisiones.md) — terreno procedural:
  malla indexada, heightmap por ruido, normales, recorte de cara trasera (winding),
  ventana infinita (terreno infinito) y escala.
- [`Practico07-Consultas.md`](Practico07-Consultas.md) — FAQ del terreno: `mitad_`,
  `esquina()`, el template de la fuente de alturas, dueño único, cada miembro,
  `init()`/`update()`/`collect()`, origen flotante y el game loop.
- [`Practico06-Decisiones.md`](Practico06-Decisiones.md) — FDM, game loop de
  paso fijo con acumulador, teclado en `InputHandler` y `to_world()`.
- [`Practico05-Decisiones.md`](Practico05-Decisiones.md) — cámara orbital,
  proyección en perspectiva, manejo del mouse y callback de redimensionado.
- [`Practico04-Decisiones.md`](Practico04-Decisiones.md) — despiece de la
  aeronave, sistema de referencia, módulo `Aircraft`, la pose con su punto de
  referencia y cómo se verifica la rotación conjunta.
- [`Practico03-Decisiones.md`](Practico03-Decisiones.md) — tupla nueva, primitivas
  paramétricas (cilindro/cono/esfera), uniforms en `Shader`, matriz de modelo, decisiones
  y cómo se verifica el orden de los índices.
- [`Practico02-Modulos.md`](Practico02-Modulos.md) — decisiones de los módulos,
  cómo se sabe que el cubo está bien (consola 24/36, 3 caras visibles, sin
  `glDelete*` en main), y la clínica del práctico (romper el dibujo).
- [`Practico02-Consultas.md`](Practico02-Consultas.md) — FAQ con las explicaciones
  completas: `offsetof`, `primitives`, depth test, la clínica de `glDrawArrays`,
  los parámetros de `cube()` y la suma de `base` en los índices.
- [`Practico02-Portabilidad.md`](Practico02-Portabilidad.md) — por qué el diseño
  por módulos permite dibujar cualquier figura nueva cambiando una sola línea
  (con el ejemplo verificado de `triangle()`).
- [`Clinica-Practico-01.md`](Clinica-Practico-01.md) — las tres roturas del
  triángulo (atributo VAO, punto y coma del shader, vértice fuera de NDC), qué
  mostró cada una, qué no, y los conceptos detrás.
- [`ResourceManager-Practico-01.md`](ResourceManager-Practico-01.md) — diseño,
  decisiones, funcionamiento interno del caché y recetas de uso.

## Contexto: roadmap del proyecto integrador

Simulador de acrobacias aéreas (entrega final con defensa oral). Módulos por clase:
shaders ✔ → primitivas 3D/Mesh/Shader ✔ → matrices ✔ (matriz de modelo) → aeronave ✔ →
cámara ✔ → FDM/game loop/input ✔ → terreno + LOD (clipmaps) ✔ → niebla leve ✔ (mejorar en P09) → texturas + cielo ✔ (P08) → iluminación + niebla + gamma ✔ (P09; mejora propia: curvatura de la Tierra) → modelo del S-211 ✔ (el `.obj` con TinyOBJLoader) → `Renderer` → cámaras → HUD → circuito de navegación.

Requerimientos mínimos (consigna del aula virtual, 29-nov): escenario 3D, aeronave
con actitud correcta, HUD (3 instrumentos: horizonte artificial, velocidad y
altímetro), control vía teclado/joystick con el FDM provisto, 3 cámaras, circuito de
navegación (5 checkpoints en orden, con indicación al alcanzar cada uno) y 2 mejoras
gráficas extras. Los requisitos de circuito de acrobacias, detección de maniobras y
puntuación quedaron sin efecto (los reemplazó el circuito de navegación). Detalle y
tareas: [`docs-ia/Proyecto-Final.md`](docs-ia/Proyecto-Final.md) y
[`docs-ia/Tareas-pendientes.md`](docs-ia/Tareas-pendientes.md).

Herramientas de IA: permitidas, declaradas y defendibles — hay que poder explicar,
romper y arreglar cualquier fragmento del código entregado.
