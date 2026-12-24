# Proyecto final — decisiones

Apunte de diseño del **proyecto final** (AcroFS, el simulador de acrobacias). Se va completando **tarea por tarea y parte por parte**: después de cada parte se prueba y recién ahí se sigue con la próxima. Para cada decisión se dice **por qué** se tomó. Sigue el formato de los apuntes de los prácticos, con su propia numeración de decisiones (desde 1).

La consigna, la rúbrica y el estado de cada requisito están en [`docs-ia/Proyecto-Final.md`](docs-ia/Proyecto-Final.md); la lista de tareas (T4 a T11), en [`docs-ia/Tareas-pendientes.md`](docs-ia/Tareas-pendientes.md).

---

## Objetivo

Cumplir lo que falta de los requisitos mínimos, en el orden de la decisión 1:

1. el **modelo poligonal del S-211** que propone la cátedra (requisito 2);
2. la **arquitectura de la filmina del 11-sep, completa**: el `Renderer`, la `Scene`, el módulo del FDM y las teclas en el `InputHandler` (rúbrica, área 5; decisiones 29 a 36);
3. **dos cámaras más**: la de cabina y la *fly-by* (requisito 5);
4. el **HUD** con altímetro, velocímetro e indicador de actitud (requisito 3);
5. el **circuito de navegación**: 10 aros en orden, con aviso al pasar cada uno (requisito 10);
6. la ayuda en pantalla y el pulido, el **documento de entrega** y la **defensa oral**.

**Punto de partida:** la escena del Práctico 09 completo (commit `51c3be3`): terreno con LOD, cielo, luz de Phong, niebla, gamma, halo, día/noche y curvatura de la Tierra, y el avión armado con primitivas.

---

## El material de clase que se usa

Leído el 22-dic: las clases de noviembre (`Clase 4/6/11/18/27 noviembre.md`, solo locales) y la carpeta `Unidad 12/`.

| Material | Qué enseña | Para qué tarea |
|---|---|---|
| Clase 18/11 y su presentación (`Unidad 12/12-CGyAV - Presentacion practico - 18Nov26.pdf`) | El HUD como **segunda pasada**: proyección ortográfica en píxeles (recalculada al cambiar la ventana), sin prueba de profundidad ni recorte de caras, con mezcla de colores, guardando y restaurando el estado. **Dibujo por instancias** (`gl_InstanceID` y atributos con divisor). **Texto** con un atlas de letras y sus métricas, una matriz por texto en un SSBO. Orden de dibujo: opacos → translúcidos → HUD. | HUD, textos del circuito, ayuda, cabina transparente |
| Clase 27/11 (consulta) | **Instrumentos 2D por capas** con las imágenes de la cátedra (pivote `T(p)·R(θ)·T(−p)`, dato → ángulo, orden del pintor). Modelo con TinyOBJLoader. Reflejo del cielo con el cubemap; **no** hacer *normal mapping*. Cámaras: primera persona, externa, cinemática, *fly-by*. Circuito de 5 puntos como mínimo. Entrega: el **viernes anterior** a la mesa. | Todo |
| `Unidad 12/intrumentos-2d/` | SVG de instrumentos por capas (licencia MIT, Marek M. Cel): altímetro, velocímetro, indicador de actitud, VSI, rumbo, coordinador de viraje, piezas de un EADI y un EHSI. 4 fuentes. | HUD |
| Unidad IX-3 y clases del 4/11 y 6/11 | Trazado de rayos: reflexión `d − 2(d·n)n`, Fresnel–Schlick (`F0 = 0,04` para vidrio), intersección rayo–plano `t = n·(v0 − O)/(n·d)`. | Paso por un aro (T7); reflejo de la cabina (decisión 7) |
| Clase 11/11 | Procesamiento de imágenes. | Nada obligatorio |
| Filmina del 11-sep (`05-CGyAV - Presentacion practico - 11Sep26.pdf`, págs. 11 y 12) y `Clase 11 septiembre.md` | La **arquitectura en capas**: aplicación (`Application · main.cpp`), sistemas (FDM, InputHandler, CameraSystem, Scene, HUD, GameLogic, Renderer), `ResourceManager` y datos compartidos (FlightData, CircuitState, CameraData), con la tabla de qué hace y qué **no** hace cada módulo. "main orquesta todo […]. No dibuja ni crea modelos." Los colores de la filmina coinciden con los cuatro criterios de su tabla (rojo: input/física; verde: lógica/CG; violeta: transversal; gris: infraestructura/datos). | T9 |
| Guías del P02 y del P06 | Los módulos en **subcarpetas** ("sólo hay que agregar el subdirectorio de los módulos a la variable LIB_DIRS"); los objetos con recursos de OpenGL tienen que morir **con el contexto vivo** ("un bloque { } alrededor de los objetos alcanza"); el esqueleto del game loop en `main`, con `escena.update(...)` y `camara.update(...)`. | T9 |

---

## Estado

| Tarea | Parte | Estado |
|---|---|---|
| T4 — Modelo del S-211 | 1. El lector y su test: primero del `.ac` (22-dic), **rehecho con el `.obj` y TinyOBJLoader** (23-dic, decisiones 26 a 28) | ✔ hecha |
| | 2. El avión en pantalla, con la escala real y sus materiales | ✔ hecha (23-dic) |
| | 3. La cabina transparente | ✘ descartada (23-dic, decisión 21): los vidrios quedan opacos |
| | 4. Las apariencias (tecla `T`): original, camuflaje y chapa | ✔ hecha (23-dic) |
| T9 — La arquitectura de la filmina (`Renderer`) | Decisiones 29 a 38 (24-dic). 1. Las carpetas por capa | ✔ hecha (24-dic) |
| | 2. El `Renderer` (terreno y avión) · 3. el fondo · 4. `FDM` y datos · 5. `Scene` · 6. teclas | pendientes (en ese orden, decisión 38) |
| T6 — Cámaras de cabina y *fly-by* | — | pendiente |
| T5 — HUD | — | pendiente |
| T7 — Circuito de 10 aros | — | pendiente |
| Ayuda en pantalla y pulido | — | pendiente |
| T8 — Documento de entrega | — | pendiente |
| T10 — Defensa | — | pendiente |

---

## Decisiones tomadas antes de implementar (22-dic)

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 1 | ¿En qué orden? | **S-211 → `Renderer` → cámaras → HUD → circuito → ayuda y pulido → documento → defensa.** | El S-211 no necesita el `Renderer`. Las cámaras, el HUD (una segunda pasada con su propio estado de la GPU) y los aros agregan dibujo nuevo: con el `Renderer` hecho, nacen en su lugar y no en `main.cpp` (1585 líneas). El orden sigue las dependencias: la cabina usa el avión nuevo, el HUD se luce desde la cabina y el circuito usa los textos del HUD. |
| 2 | ¿Dónde se documenta? | **Este archivo**, con decisiones numeradas desde 1. | El P09 está cerrado. De acá sale el documento de entrega (T8). |
| 3 | ¿Cómo es el HUD? | **Instrumentos 2D por capas** para los tres obligatorios (con las imágenes de la cátedra) **+ una capa de texto dibujada por instancias** (lecturas en números, "ARO 3/10", el tiempo, la ayuda). | Los instrumentos por capas son lo que recomendó el profesor el 27/11 y lo que anotó el usuario. El texto hace falta igual y es la técnica de la clase del 18/11. "¿Cómo se proyecta y renderiza el HUD sobre la escena 3D?" es una pregunta de ejemplo del examen. |
| 4 | ¿De qué archivo se lee el modelo? | **El `.ac` (AC3D), con un lector propio.** *(Reemplazada por la 26: se lee el `.obj` con TinyOBJLoader.)* | Es el único que conserva las **piezas con nombre** (alerones, timones, cabina): se pueden mover más adelante. A cambio no trae normales, y hay que calcularlas (decisión 12). Se descartaron el `.obj` con TinyOBJLoader (lo nombró el profesor; más simple, pero el avión queda en una sola pieza) y un lector de OBJ propio. |
| 5 | ¿Qué tamaño? | **El real:** 9,31 m de largo, o sea **0,931 u**. | Respeta 1 u = 10 m y se defiende con un número. El avión de primitivas medía 1 u: la diferencia es de un 7 %. |
| 6 | ¿Cómo se pinta? | La tecla **`T`** cambia **juegos de materiales**: original (el del archivo), mate militar, metal y colores por material (para depurar). El camuflaje y la chapa de hoy se quedan **solo si** se ven bien con las coordenadas de textura del modelo (se decide con una captura). *(Al final quedaron original, camuflaje y chapa: decisión 25.)* | Es lo del 27/11 ("un material mate, tipo militar, y otro más brillante") y conserva la tecla `T`. El modelo es casi todo blanco y no trae textura propia. |
| 7 | ¿Reflejo del cielo (*environment mapping*) en el metal y la cabina? | **Después de terminar lo obligatorio**, como pulido. | Es barato (el cubemap ya existe) y une el 27/11 con Fresnel–Schlick (6/11), pero el profesor pidió cerrar primero lo obligatorio. De noche el reflejo tiene que oscurecerse como el cielo: no es solo leer el cubemap. |
| 8 | ¿La cabina (50 % transparente)? | **Transparencia de verdad:** mezcla de colores, sin escribir en el z-buffer pero con la prueba de profundidad activa, dibujada **después del fondo**. *(Reemplazada por la 21: el fuselaje está hueco debajo y los vidrios quedan opacos.)* | Es la regla de la clase del 18/11 (opacos → translúcidos → HUD). Va después del fondo porque el fondo se dibuja donde el z-buffer sigue vacío: si la cabina fuera antes, el fondo la pisaría donde detrás hay cielo. La cámara de cabina necesita ver a través. |
| 9 | ¿El recorte de caras traseras? | **Prendido**, verificado con capturas. Si aparecen agujeros, se apaga solo para el avión. | Dibuja la mitad de las caras. Desde la cabina, el vidrio no se dibuja (se ve su cara de atrás). (Las caras "de dos lados" se resuelven con la decisión 13, y con el `.obj`, con la 27: se duplican todas menos el vidrio.) |
| 10 | ¿Se conserva el avión de primitivas? | **No: se reemplaza.** | Un solo avión, sin tecla extra. El de primitivas queda en la historia de git y en los apuntes del P03/P04 y P09. El módulo `Primitives` sigue (sus tests, y el toro de los aros en T7). |
| 11 | ¿Dónde va la carga y cómo se prueba? | En el **`ResourceManager`**, C++ puro y sin OpenGL, con un **test nuevo** sin ventana. | Es lo que dice la arquitectura ("`ResourceManager` carga shaders, texturas y modelos"), y el test da números para la defensa. |

---

## Decisiones de la Parte 1 (22-dic)

Aparecieron al escribir el lector. Las dicta el formato del archivo o se eligieron midiendo, y no cambian ninguna decisión anterior.

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 12 | ¿Cómo se calculan las normales (el `.ac` no las trae)? | Por **esquina**: si la superficie es **plana**, la normal de la cara; si es **suave**, el promedio de las normales de las caras suaves que comparten ese vértice y forman con esta cara un ángulo **menor o igual al de corte** (`crease`) del objeto. La normal de cada cara se calcula por el **método de Newell**, unitaria (sin pesar por el área). *(Reemplazada: el `.obj` trae las normales; decisión 26.)* | Es lo que dice el formato: cada superficie avisa si es suave y cada objeto trae su ángulo de corte (45° el avión, 30° la cabina). Se compararon tres variantes con las normales del `.obj` (el mismo avión, exportado con normales): esta es la que más coincide, el **80 %** de las esquinas a menos de 1° y el **92,7 %** a menos de 5°. Pesando por el área: 58 % y 88 %; sin el ángulo de corte: 47 % y 55 %. |
| 13 | ¿Qué se hace con las superficies "de dos caras" (320 polígonos)? | Se **duplican**: una copia con el giro al revés y la **normal opuesta**. *(Reemplazada por la 27: con el `.obj` se duplican todas las caras menos el vidrio.)* | Con el recorte de caras prendido (decisión 9), una cara sola desaparece desde atrás. Con la copia se ve de los dos lados, y cada lado se ilumina con su normal. Cuesta 578 triángulos (5310 → 5888). Se descartó apagar el recorte para todo el avión (dibuja el doble y contradice la 9). |
| 14 | ¿Cómo se cortan los polígonos en triángulos? | Por **recorte de orejas** (*ear clipping*). *(Reemplazada: TinyOBJLoader trae su propio recorte de orejas; decisión 26.)* | 22 polígonos del S-211 son **cóncavos**. El abanico (todos los triángulos desde la primera esquina) dejaba **10 triángulos al revés** en 9 de ellos; 5 se verían (el mayor, de unos 15 × 15 cm reales). Con las orejas: 0 al revés y la misma área (diferencia de 10⁻¹²). |
| 15 | ¿Cómo se reparte el trabajo? | El **`ResourceManager`** abre el archivo y cachea (`load_model_ac`); el **`LectorAC3D`** convierte el texto en mallas, leyendo de un `std::istream`. Las posiciones quedan en los **ejes y unidades del archivo**: el cambio a la escena (ejes, escala real) lo hace `Aircraft` (Parte 2). *(Reemplazada por la 26: ahora el lector es `LectorOBJ`; el reparto entre el `ResourceManager` y el lector sigue igual.)* | El test le pasa al lector modelos chicos escritos en memoria, sin archivos. Convertir el texto (normales, triángulos, dos caras) no tiene que ver con el caché. El lector no sabe nada de la escena (Z arriba, 1 u = 10 m). |

### Decisión agregada el 23-dic

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 16 | ¿Se hace *normal mapping* (un mapa de normales que agrega relieve chico, como remaches o juntas, sobre la textura)? | **No.** Se saca de las mejoras posibles. | No hay un mapa de normales hecho para el S-211: el único que hay es el de la chapa (`chapa_normal_gl.jpg`), pensado para una textura repetida, y las coordenadas de textura del modelo parecen hechas para otra imagen (la pintura del Alpha Jet). El profesor recomendó no hacerlo sin un mapa hecho para el modelo (27/11). Además, no reemplaza a la decisión 12: el mapa inclina la normal **a partir** de la del vértice, así que las normales del modelo hacen falta igual. |

### Decisiones de la Parte 2 (23-dic)

Aparecieron al poner el avión en pantalla. Siguen criterios que ya estaban (la guía del P04, el plan de las partes) y no cambian ninguna decisión anterior.

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 17 | ¿Dónde va el **punto de referencia** de la pose (el centro de gravedad, alrededor del cual gira el avión)? | **A 0,438 del largo desde la nariz** (0,408 u), en el plano de simetría y **a media altura del fuselaje** en esa estación (y = −0,19 en el archivo). El origen del sistema del avión queda en la estación de la nariz y a esa altura: el eje X pasa por el centro de gravedad. | El 0,438·L lo da la cátedra: es la figura del S-211 de la guía del Práctico 04 ("Posición del punto de referencia para aplicar transformaciones de pose"), el mismo criterio del avión de primitivas. La figura lo dibuja a media altura del fuselaje; en el modelo, en esa estación, la panza está en y = −0,50 y el techo de la cabina en +0,13. (En `Final/` no hay otro dato: el FDM trabaja con el centro de gravedad como origen, sin geometría.) |
| 18 | ¿Qué hace la tecla **`T`** hasta la Parte 4? | **Solo avisa** por consola. El avión se pinta con los **materiales del archivo**; la tecla **`U`** (imagen de prueba) sigue andando. | Las apariencias del P08 (camuflaje, metal gris, colores de las piezas) dependían de las 7 piezas de primitivas: sus repeticiones de textura y sus colores eran por pieza. Las del S-211 son los juegos de materiales de la decisión 6, que son la Parte 4. La `U` sirve ahora para mirar las coordenadas de textura del modelo antes de decidir si el camuflaje y la chapa se usan. |
| 19 | ¿Cómo se pasa el material del archivo al de Phong {kd, ks, ns}? | **kd = rgb, ks = spec, ns = shi** (al menos 1). Se ignoran `amb` (el proyecto usa ka = kd) y `emis` (0 en todo el modelo). `trans` se usa en la Parte 3: hasta entonces la cabina se ve **opaca**. | Son los mismos significados: rgb es el color difuso, spec el brillo y shi su exponente. `rgb` es un color elegido a ojo (sRGB): el shader lo pasa a lineal, como cualquier kd. Con `ns` = 0 toda la cara brillaría igual (`pow(x, 0) = 1`). |

### Decisión agregada al terminar la Parte 2 (23-dic)

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 20 | La tecla **`X`** (M en lugar de la matriz normal, del P09) ya no cambia nada a la vista. ¿Se deja o se saca? | **Se saca.** `dibujar_items` manda siempre la matriz normal `(M⁻¹)ᵀ`. | El S-211 tiene escala uniforme: `M` y la matriz normal dan la misma dirección. El profesor pidió que no haya teclas que no hacen nada (27/11). La matriz normal se sigue usando porque es lo correcto en general, y en la defensa se explica con la cuenta: con escala no uniforme, `M·n` deja de ser perpendicular. |

### Decisión de la Parte 3 (23-dic)

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 21 | El fuselaje está **hueco** debajo de la cabina: con el vidrio transparente se vería el suelo a través del avión. ¿Qué se hace? (reemplaza a la decisión 8) | **Los vidrios quedan OPACOS**, con el material del archivo (gris azulado, brillo 64). La Parte 3 se descarta. | Se ven bien y no muestran el hueco. La cámara de cabina (T6) igual ve hacia afuera: desde adentro los vidrios son caras de atrás y el recorte de caras no los dibuja. Ahorra trabajo para llegar antes a lo obligatorio. Lo único que se pierde es el efecto de vidrio visto desde afuera. |

### Decisiones de la Parte 4 (23-dic)

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 22 | ¿Con qué apariencia arranca el programa? | Con la **original** (los materiales del archivo: blanco). | Elección del usuario: es el avión tal como lo da la cátedra. Los otros juegos están a un `T` de distancia. |
| 23 | ¿De qué color es el mate militar? | **Gris de baja visibilidad**, (0,52; 0,55; 0,58) en sRGB, con brillo débil (`ks` 0,10, `ns` 8). *(Sin efecto: el mate militar se sacó, decisión 25.)* | El de muchos jets militares actuales. Sobre el pasto verde se distingue; un avión oliva casi no se vería. |
| 24 | ¿Qué piezas cambian con cada juego? | **Solo la pintura**: los materiales opacos que no son negros. El vidrio y la tobera quedan como en el archivo. | Si cambiara todo, la cabina y la tobera quedarían del color del fuselaje y se perderían. |
| 25 | Después de ver las capturas de los seis juegos, ¿cuáles quedan en la tecla `T`? | **Original, camuflaje y chapa.** Se sacan el mate militar, el metal liso y los colores por material. | Elección del usuario con las capturas a la vista: el camuflaje y la chapa se ven bien con las coordenadas del modelo (decisión 6), y el mate y el metal se parecían mucho entre sí. |

### Decisiones de la migración al `.obj` (23-dic)

El usuario pidió pasar el S-211 al `.obj` + `.mtl`: el código queda más fácil de entender y explicar, y es lo que recomendó el profesor (27/11). Antes de decidir se comprobó, con programas aparte, que es el mismo avión: los 2877 vértices y las coordenadas de textura de las 11 060 esquinas son idénticos, y los 5 materiales también (el `.mtl` los numera distinto).

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 26 | ¿Con qué se lee el `.obj`? (reemplaza a las 4, 12, 14 y 15) | Con **TinyOBJLoader v2.0.1** (licencia MIT, un solo archivo: `third_party/tinyobjloader/tiny_obj_loader.h`). Lo propio es `LectorOBJ`: convierte lo que devuelve en una malla por material. | Es lo que nombró el profesor. Lee el `.obj` y el `.mtl` y corta los polígonos con su **propio recorte de orejas**: probado con el S-211, de 5310 triángulos solo 6 quedan al revés, y son astillas (la mayor, 0,8 cm² reales). Las **normales vienen en el archivo**. El código propio baja de ~750 líneas a ~300, con comentarios. Se pierden las piezas con nombre (alerones, timones): el `.obj` es una sola pieza. |
| 27 | ¿Qué se hace con las caras de dos lados? (reemplaza a la 13) | Se **duplican TODAS** al cargar (una copia al revés con la normal opuesta), **menos las del vidrio** (opacidad < 1). | El `.obj` no dice qué caras se ven de los dos lados (el `.ac` marcaba 320: los alerones, la tobera, las tomas de aire…). Así ninguna desaparece con el recorte de caras, y desde la cabina el vidrio sigue sin tapar la vista (decisión 21). Cuesta 10 242 triángulos en vez de 5310: nada para la GPU. |
| 28 | ¿Qué pasa con el código del AC3D? | **Se borra** (`LectorAC3D`, `ModeloAC`, el `.ac` y su test). | El código que no se usa confunde en la defensa. Nunca se commiteó: queda descrito en este apunte (Parte 1, primera versión). |

---

## Decisiones de T9 — la arquitectura de la filmina, completa (24-dic)

El usuario pidió seguir **tal cual** la arquitectura de la filmina del 11-sep y cubrirla al 100 %. Antes de preguntar se comparó el código con la filmina, caja por caja (detalle en `Arquitectura-Proyecto.md`, "Revisión del 24-dic"). Lo que faltaba: el **`Renderer`** (dibujaban `main` y el `Skybox`), una **`Scene`** que agrupe el terreno, el cielo y el avión, el **módulo del FDM**, las **teclas de opciones** en el `InputHandler` y tres estructuras que no eran solo datos (`Iluminacion`, `FlightData` e `ImageData`). `HUD`, `GameLogic` y `CircuitState` llegan con sus tareas (T5 y T7).

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 29 | ¿Cómo se organizan los archivos? | **Carpetas por capa:** `src/main.cpp` (aplicación), `src/sistemas/` (con `escena/` adentro: `Scene`, `Terrain`, `Skybox`, `Aircraft`, `DiaNoche`, `Curvatura`), `src/infraestructura/` (`ResourceManager`, `LectorOBJ`, `Shader`, `Mesh`, `Texture`, `Primitives`) y `src/datos/`. Se mueven con `git mv`, en una parte propia y sin cambiar código. | El árbol muestra las capas de la filmina sin abrir un archivo, y los módulos nuevos nacen en su lugar. La guía del P02 ya lo preveía ("sólo hay que agregar el subdirectorio de los módulos a la variable LIB_DIRS"), y el esqueleto del trazador de rayos de la cátedra también usa subcarpetas (`src/rt/`, `src/escenas/`). |
| 30 | ¿Hay una clase `Scene`? | **Sí.** Es dueña de `Terrain`, `Skybox`, `Aircraft`, `DiaNoche` y las texturas de la escena; calcula la `Iluminacion` de cada cuadro (hoy, ~110 líneas de `main`) y entrega las piezas a dibujar. En T7 suma los aros. | Es la caja "Scene (terreno, skybox, modelo)" de la filmina, y la guía del P06 ya escribe `escena.update(...)` en el game loop. Es lo que más achica `main`; las clases de adentro no cambian. |
| 31 | ¿Cómo sabe el `Renderer` con qué programa dibujar cada pieza? | **Lo dice el `RenderItem`:** un campo `programa` (terreno o aeronave), como ya dice qué textura usa. Hay una sola lista. | El `Renderer` no sabe qué es un terreno o un avión: recibe malla, matriz, material y programa ("no sabe cómo se construye el avión ni el cielo", clase del 11-sep). Los aros de T7 entran sin tocarlo. |
| 32 | ¿Quién es dueño de los shaders y de las texturas? | Los **3 programas** (terreno, aeronave y fondo) y sus uniforms, del **`Renderer`**; las **texturas, de quien las usa** (la `Scene` y el `Skybox`). `main` no queda dueño de nada de la GPU. | El programa es parte del pipeline ("Renderer: pipeline OpenGL, estado de GPU"); qué imagen lleva cada pieza lo decide la escena (teclas `U`, `T` e `I`). El `RenderItem` ya lleva la textura como puntero no dueño. |
| 33 | ¿El FDM es un módulo propio? | **Sí: una clase `FDM`** que envuelve a `dlfdm::FDMSolver`. Arranca en el trim, da **un paso** de 1/120 s y entrega `FlightData` (`to_world` pasa adentro y `FlightData` queda solo datos). El acumulador sigue en el game loop de `main`. | Tiene su caja en la filmina, y la rúbrica pide "integración correcta del FDM provisto". El game loop es de la aplicación (filmina: "punto de entrada, game loop, orquestación"). |
| 34 | ¿Dónde se atienden las teclas de opciones? | En el **`InputHandler`**, que entrega un struct de solo datos (`Opciones`) con lo que hoy guarda `AppContext`; cada módulo lee lo suyo. | La filmina: "InputHandler: teclado / joystick". Hoy son ~210 líneas de `main` (26 teclas). Las teclas de las cámaras (T6) nacen ahí. |
| 35 | ¿Se crean ahora las pasadas de translúcidos y del HUD? | **No.** Se fija y se documenta el **orden del cuadro** (borrar → opacos → fondo → translúcidos → HUD), pero cada pasada se programa cuando llega su contenido: el HUD en T5; los translúcidos en T7, si los aros pasados son semitransparentes. Tampoco se crean vacíos `HUD`, `GameLogic` ni `CircuitState`. | El código vacío no se puede probar ni mostrar; es la regla de siempre ("cada capa llega con su práctico"). El orden es el de la clase del 18/11. |
| 36 | ¿Qué se hace con el `.gitignore`? | Se **anclan sus patrones a la raíz** (`/02*`, `/Terr*`, …). | Sin la `/` valían en cualquier carpeta: `02*` a `08*` (pensados para las presentaciones de la raíz) dejaban afuera **17 capturas** de la documentación (las 02 a 08 de `docs-p08/img/`, `docs-p09/img/` y `docs-final/img/`), y `Terr*` coincidía con `src/core/Terrain.*`: al mover archivos de carpeta (decisión 29) con `mv` en lugar de `git mv`, habrían salido del repositorio sin aviso. Verificado: lo de la raíz sigue ignorado y las 17 capturas aparecen en `git status`. |

Las dos últimas, después de buscar qué dicen las clases y las guías (lo pidió el usuario):

| # | Pregunta | Decisión | Por qué |
|---|---|---|---|
| 37 | ¿La capa de aplicación es `main.cpp` o una clase `Application`? | **`main.cpp`**, mucho más corto: crea la ventana y el contexto, crea los sistemas, corre el game loop y atiende los callbacks de GLFW. | El profesor no propone la clase: la filmina dice "Application · main.cpp" y su tabla "main / Application" (dos nombres de la misma capa); el apunte del 11-sep habla de `main` ("orquesta todo, gestiona los módulos y ejecuta el programa"); la guía del P06 escribe el game loop en `main` (`escena.update(...)`, `camara.update(...)`); la guía del P02 resuelve el orden de destrucción con "un bloque { } alrededor de los objetos", y su plantilla y el esqueleto del trazador de rayos tienen todo en `main`. Una clase movería el mismo código a otro archivo y agregaría una trampa: los miembros se destruyen **después** del cuerpo del destructor, así que si el destructor cierra la ventana, los objetos de la GPU mueren sin contexto (violación de segmento). |
| 38 | ¿En qué orden se hacen las partes? | **Carpetas → `Renderer` → fondo → `FDM` y datos → `Scene` → teclas.** | El profesor no fija un orden para esto: la filmina dice **qué** módulos hay, no **cuándo** se hacen (sus únicos órdenes son de funcionalidades: el roadmap del 21-ago y las prioridades del 27/11, ya seguidos por la decisión 1). El orden **no cambia la arquitectura final**, solo cómo queda el programa entre una parte y otra. Las carpetas van primero para que lo nuevo nazca en su lugar; el `Renderer`, enseguida, porque es lo más importante; el fondo lo completa; el `FDM` es chico e independiente; las teclas van al final porque las `Opciones` las leen la `Scene` y el `Renderer`. |

**Arreglos chicos del mismo día:** se restauró el comentario de `LectorOBJ.h` (líneas 4 a 6, se había borrado parte del texto) y se sacó una línea vieja de la consola ("aeronave : escena compuesta por primitivas"). Compila sin avisos y los seis tests pasan.

---

## T4 — El modelo del S-211

> **Rutas:** los archivos que siguen existiendo se citan con su ruta de hoy (desde el 24-dic, en carpetas por capa: decisión 29). Los del lector AC3D (Parte 1, primera versión) se borraron antes de la mudanza y quedan con la ruta de entonces, `src/core/`.

### Parte 1 — El lector AC3D (22-dic) — *historia: se reemplazó por el lector OBJ (abajo, decisiones 26 a 28)*

**Qué se hizo:**

| Archivo | Qué es |
|---|---|
| `assets/models/s211/s211-v3.ac` (nuevo) | El modelo, copiado **sin cambios** del zip de la cátedra. Su origen, en `assets/models/LICENCIAS.md` (nuevo). |
| `src/core/ModeloAC.h` (nuevo) | Solo datos: los materiales del archivo (`MaterialAC`) y una pieza por cada par (objeto, material) (`PiezaAC`: nombre, material y su `MeshData`), más los contadores de la lectura. |
| `src/core/LectorAC3D.h/.cpp` (nuevo) | `leer_ac3d(istream, origen)`: lee el texto y arma las mallas (decisiones 12 a 14). |
| `src/core/ResourceManager.h/.cpp` | `load_model_ac(clave, archivo)` y `get_model_ac(clave)`, con su caché, como las imágenes. |
| `tests/main_test_ac3d.cpp` (nuevo) | El test: 41 verificaciones. |

El avión de la pantalla **todavía es el de primitivas**: el modelo se usa en la Parte 2.

#### El formato AC3D, con el alerón derecho del S-211

```
AC3Db                                    <- encabezado
MATERIAL "ac3dmat1" rgb 1 1 1  amb 0.2 0.2 0.2  emis 0 0 0  spec 0.2 0.2 0.2  shi 16  trans 0
OBJECT world                             <- la raíz
kids 8                                   <- 8 hijos
OBJECT poly
name "aileron-right"
loc 0.107003 -0.131093 0                 <- corrimiento respecto del padre
crease 45.000000                         <- ángulo de corte para suavizar
numvert 6                                <- vértices (x y z)
0.231953 -0.0622161 -0.971664
...
numsurf 5                                <- superficies
SURF 0x30                                <- polígono + suave (0x10) + dos caras (0x20)
mat 1                                    <- material 1
refs 3                                   <- 3 esquinas: vértice, u, v
...
kids 0
```

#### Qué hace el lector con cada polígono

1. Le **suma el `loc`** de su objeto y de sus padres.
2. Calcula su **normal de cara por Newell**: suma, arista por arista, el área proyectada sobre cada plano de coordenadas. Da un vector perpendicular de largo igual a 2 × el área, que apunta hacia donde el polígono se ve antihorario. Usa todos los vértices, así que sirve para polígonos cóncavos o un poco alabeados. Ejemplo: el cuadrado (0,0,0) (0,0,1) (1,0,1) (1,0,0) da (0, 2, 0).
3. Calcula la **normal de cada esquina** (decisión 12). Ejemplo del test, un techo de dos aguas que forman 40°: con `crease 45` la cumbrera se suaviza (un solo vértice con normal (0, 1, 0)); con `crease 30` queda viva (un vértice por agua, cada uno con la normal de su agua).
4. Lo corta en triángulos por **recorte de orejas** (decisión 14). Una *oreja* es una esquina convexa cuyo triángulo con sus dos vecinas no contiene ningún otro vértice: se corta, se saca la esquina y se repite. Ejemplo del test, el "dardo" A(0,0) B(2,1) C(0,2) D(0,5;1): el abanico desde A da (A, C, D) al revés; las orejas dan (D, A, B) y (B, C, D), que suman el área del dardo (1,5).
5. Si es **de dos caras**, agrega la copia al revés (decisión 13).
6. Junta las esquinas iguales (mismo vértice, misma normal, mismo (u, v)) en un solo vértice de la malla, la regla de la tupla del Práctico 03.

**Lo que no soporta**, y avisa con un error en lugar de leer mal: `rot` (una rotación por objeto: el S-211 no la usa y sin un ejemplo no se puede verificar en qué orden la escribe el formato) y otro encabezado que no sea `AC3Db`. Las texturas del archivo se ignoran (el S-211 no trae). Los errores dicen el archivo y la línea: `LectorAC3D: texto de prueba, línea 6: "rot" (rotación del objeto) no está soportado por este lector`.

#### Lo que se encontró en el archivo

- **8 objetos** colgados de la raíz, cada uno con su `loc` y sin `rot`. Las coordenadas del `.obj` son las del `.ac` más el `loc`: verificado en los 2877 vértices (diferencia máxima 6·10⁻⁶, el redondeo de los decimales escritos).
- Los **finales de línea son de Windows** (`\r\n`): el lector saca el `\r`.
- **Los 5 materiales son los mismos del `.mtl`**, con otra numeración (`acmat_0` del `.mtl` = `ac3dmat1` del `.ac`, y así). El apunte del modelo decía que "no coincidían": era solo la numeración. Por material: 0 negro (la tobera, 48 polígonos), 1 blanco mate (1591), 2 gris claro (34), 3 blanco con brillo 64 (973), 4 "transparent" (la cabina, 209).
- **320 polígonos de dos caras**: los alerones (10), 2 del timón de profundidad, la tobera (48), las piezas grises (34, ¿tomas de aire?) y 226 más del resto del avión. Además, **4 líneas** (no son caras), **22 polígonos cóncavos** y ninguno sin área (el más chico mide 7·10⁻⁹ unidades², unos 0,04 mm² reales).

Las 11 piezas (objeto, material), con sus triángulos contando la copia de dos caras:

| Pieza | Material | Triángulos |
|---|---|---|
| `aileron-right`, `aileron-left` (alerones) | 1 blanco | 16 cada uno (8 + 8 de la copia) |
| `rudder` (timón de dirección) | 3 blanco brillante | 14 |
| `verriere`, `verriere1`, `verriere2` (cabina) | 4 transparente | 98 + 208 + 72 |
| `elevator` (timón de profundidad) | 1 blanco | 18 |
| `plane` (el resto) | 0 negro / 1 blanco / 2 gris / 3 blanco brillante | 144 / 3367 / 136 / 1799 |
| **Total** | | **5888** |

#### Verificación

- **El test, 41 de 41.** Con modelos chicos escritos en el test: el cuadrado (materiales con nombre con espacio, texto de `data`, finales de línea de Windows, normal de cara), el techo (suave con 45°, vivo con 30° y plano), la hoja de dos caras, el dardo, un árbol de objetos (el `loc` se suma de padre a hijo y las líneas se ignoran) y los errores (encabezado, `rot`, material y vértice fuera de rango, archivo cortado). Con el S-211: los conteos, las 11 piezas, los materiales, la caja del modelo (x de −1,940 a 1,948, y de −0,506 a 0,804, z ±1,741), las normales unitarias y del lado de afuera en todos los triángulos (salvo 11 astillas de menos de 0,06 cm² reales, que no se revisan), y el caché.
- **Los números esperados del S-211 salieron de otro programa** (un análisis en Python, aparte), no de este lector.
- **Las normales contra el `.obj`**, en el mismo análisis aparte (ver la decisión 12).
- **Proporciones:** con el largo real (9,31 m), la envergadura del modelo da 8,34 m; la real es 8,43 m (1 % menos).
- Compila sin avisos (`make clean && make`), los **seis tests** pasan y el programa arranca igual que antes.

#### Cómo probarlo

```bash
g++ -std=c++17 -Wall -Wextra -I./src -I./third_party/stb src/core/ResourceManager.cpp \
    src/core/LectorAC3D.cpp tests/main_test_ac3d.cpp -o build/test_ac3d && ./build/test_ac3d
```

Tiene que terminar con `TODO OK`. El test del `ResourceManager` (`test_rm`) ahora también necesita `src/core/LectorAC3D.cpp` en su línea de compilación.

#### Lo que sigue

La **Parte 2**: el avión en pantalla (hecha el 23-dic, abajo).

### Parte 1, rehecha — El lector OBJ con TinyOBJLoader (23-dic)

**Qué se hizo:**

| Archivo | Qué es |
|---|---|
| `third_party/tinyobjloader/tiny_obj_loader.h` (nuevo) | La biblioteca, v2.0.1, bajada del repositorio oficial. Su licencia (MIT) está al principio del archivo. |
| `assets/models/s211/s211-v3.obj` y `.mtl` (nuevos) | El modelo, copiado **sin cambios** del zip de la cátedra (el `.ac` se borró). |
| `src/datos/ModeloOBJ.h` (nuevo) | Solo datos: los materiales del `.mtl` (`MaterialOBJ`: Kd, Ks, Ns y la opacidad) y una pieza por material (`PiezaOBJ`), más los contadores. |
| `src/infraestructura/LectorOBJ.h/.cpp` (nuevo) | `leer_obj(archivo)` y `leer_obj_de_texto(obj, mtl)` (para el test). Llama a TinyOBJLoader y convierte. |
| `src/infraestructura/ResourceManager.h/.cpp` | `load_model_obj` / `get_model_obj` en lugar de los del AC3D. |
| `src/sistemas/escena/Aircraft.h/.cpp`, `src/main.cpp` | Usan `ModeloOBJ`. La matriz local, el punto de referencia y las apariencias **no cambiaron**: las coordenadas del `.obj` son las mismas. |
| `tests/main_test_obj.cpp` (nuevo) | El test: 27 verificaciones. |
| `Makefile` | Agrega `./third_party/tinyobjloader` a los encabezados. |

#### Qué devuelve TinyOBJLoader y qué hace `LectorOBJ`

La biblioteca devuelve tres listas **planas** de números compartidas por todo el modelo: los vértices (`x0 y0 z0 x1 y1 z1 …`), las normales y las coordenadas de textura. Por cada triángulo, devuelve tres **esquinas**, y cada esquina dice qué vértice, qué normal y qué (u, v) usa, más el material del triángulo. `LectorOBJ`:

1. **Copia los materiales** del `.mtl`: `kd` = Kd, `ks` = Ks, `ns` = Ns y la opacidad (`d`, o 1 − `Tr`: el vidrio del S-211 trae `Tr 0.5`).
2. **Arma una pieza por material.** Por cada esquina, la posición, la normal y el (u, v) **del archivo**. Dos esquinas son el mismo vértice si usan los mismos índices (la regla de la tupla del P03). Como el S-211 trae **una normal por esquina** (11 060), casi no se comparten: quedan 21 244 vértices. No importa, son ~1 MB.
3. **Duplica las caras opacas** (decisión 27): justo después de cada triángulo, su copia con el giro al revés (0, 2, 1) y la normal opuesta.
4. **Valida los índices.** TinyOBJLoader solo *avisa* si una cara nombra un vértice que no existe. Además, si un triángulo no trae normal, usa la de la cara (producto cruz); el S-211 las trae todas.

#### Verificación

![El S-211 leído del .obj](docs-final/img/04-s211-desde-el-obj.jpg)

- **El test, 27 de 27.** Con un modelo chico escrito en el test (un cuadrado de pintura y un triángulo de vidrio): los materiales, una pieza por material, las normales y las (u, v) del archivo, la copia al revés (sí en la pintura, no en el vidrio), la línea ignorada, un triángulo sin normales y los errores. Con el S-211: 5 materiales, 5 piezas (2979 × 2, 1813 × 2, 378 del vidrio, 68 × 2 y 72 × 2 triángulos), 10 242 en total, la caja del modelo, normales unitarias y, en cada pieza opaca, la **suma de las normales geométricas da cero** (cada cara tiene su copia al revés).
- **Los números esperados salieron de otro programa**, que usa TinyOBJLoader directo, sin `LectorOBJ`.
- **En pantalla** (la imagen): el avión, las normales (`V`) y el camuflaje se ven igual que con el `.ac`. Desde atrás y abajo no hay agujeros: la tobera se ve oscura por dentro. Lo claro de la panza es el costado que mira al sol, que está bajo a las 16:00.
- Compila sin avisos (los únicos de la biblioteca, funciones sin usar, se silencian alrededor del `#include`). Los seis tests pasan.

#### Cómo probarlo

```bash
g++ -std=c++17 -Wall -Wextra -I./src -I./third_party/stb -I./third_party/tinyobjloader src/infraestructura/ResourceManager.cpp \
    src/infraestructura/LectorOBJ.cpp tests/main_test_obj.cpp -o build/test_obj && ./build/test_obj
make clean && make && ./bin/ogl-app
```

El test tiene que terminar con `TODO OK`. Al arrancar, el programa dice `avion : S-211 (models/s211/s211-v3.obj): 5 piezas, 5 materiales, 5310 triangulos (10242 con las copias de dos caras)`.

### Parte 2 — El avión nuevo en pantalla (23-dic)

**Qué se hizo:**

| Archivo | Qué cambió |
|---|---|
| `src/sistemas/escena/Aircraft.h/.cpp` | `init(modelo, largo)` recibe el S-211 **ya leído**: sube una malla por pieza (11 con el `.ac`; desde la migración, 5: una por material), le pone a cada una el material del archivo (decisión 19) y arma **una** matriz local y el punto de referencia (decisión 17). Se borró el armado de primitivas (decisión 10). `update()` (la pose) y `collect()` no cambiaron. `AparienciaAvion` queda con `Original` y `PruebaUV` (decisión 18; la Parte 4 sumó camuflaje y chapa). |
| `src/main.cpp` | Carga el modelo (`resources.load_model_ac("s211", "models/s211/s211-v3.ac")`; desde la migración, `load_model_obj("s211", "models/s211/s211-v3.obj")`) y llama a `avion.init(modelo, kLargoS211 / kMetrosPorUnidad)`, con `kLargoS211 = 9,31` m (decisión 5). Al arrancar informa: 11 piezas, 5 materiales, 5888 triángulos, 0,931 u. La tecla `T` avisa que las apariencias llegan en la Parte 4. |

#### Del archivo al avión: una matriz local

El archivo usa otros ejes (nariz hacia −X, arriba +Y, ala derecha hacia −Z) y otras unidades. Como el modelo ya viene armado, **todas las piezas comparten la misma matriz local** (decisión 15):

```
Mlocal = S(s) · Rx(+90°) · T(−origen)
```

1. **`T(−origen)`** lleva el origen del avión al (0, 0, 0). El origen es la nariz (x = −1,940), a la altura del punto de referencia (y = −0,19).
2. **`Rx(+90°)`** gira los ejes: `(x, y, z) → (x, −z, y)`. Con la regla de `Rx(θ)`: `y' = y·cos θ − z·sin θ = −z` y `z' = y·sin θ + z·cos θ = y`. Lo que en el archivo era arriba (+Y) pasa a +Z, y el ala derecha (−Z) pasa a +Y. Es una **rotación**: no espeja, así que el giro de las caras se conserva y el recorte de caras traseras sigue funcionando.
3. **`S(s)`**, una escala **uniforme**: `s = 0,931 u / 3,888 = 0,2394` u por unidad del modelo. Al ser igual en los tres ejes, no deforma las normales.

| Punto | En el archivo | En el avión (u) |
|---|---|---|
| Punta de la nariz | (−1,940; −0,437; 0) | (0; 0; −0,059) |
| Centro del alerón derecho | (0,422; −0,191; −1,292) | (0,566; **+0,309**; 0) |
| Centro del timón de dirección | (1,556; 0,326; 0) | (0,837; 0; **+0,124**) |
| Punto de referencia | (−0,237; −0,19; 0) | (**0,408**; 0; 0) |

Esos números salen de aplicar la misma matriz a los puntos del modelo, en un programa aparte. El alerón derecho queda del lado +Y, el timón arriba (+Z) y la nariz en x = 0. El determinante de la parte 3×3 es `s³` > 0: no espeja.

#### Verificación

![El S-211 en pantalla](docs-final/img/01-s211-en-pantalla.jpg)

- **Con luz** (arriba a la izquierda): la forma del S-211 se reconoce, con el ala en flecha, la deriva, las tomas de aire y la cabina opaca (queda así: decisión 21). La nariz apunta hacia donde vuela y el lado del sol está más claro.
- **Normales como color, `V`** (arriba a la derecha): degradés suaves y sin manchas. Arriba de las alas y del estabilizador, lila (+Z); el costado del fuselaje, verde (+Y). Las aristas vivas quedan marcadas: el borde de las alas y el encuentro de la deriva con el fuselaje.
- **La imagen de prueba, `U`** (abajo a la izquierda): las coordenadas de textura del modelo son un **despliegue de verdad**. Cada parte muestra un pedazo de la imagen, más o menos a la misma escala, y algunas están **espejadas**: en el ala se lee "RIBA" al revés. Sirve para la Parte 4 (¿se ven bien el camuflaje y la chapa?).
- **Desde abajo** (abajo a la derecha): sin agujeros, con la tobera negra (sus caras son de dos lados: decisión 13). Abajo el avión se ve gris parejo porque solo le llega la luz ambiente: el sol está arriba (como en el P09).
- **El alabeo:** con las flechas el avión se inclina y la luz sigue al sol. La pose es la misma del P06, y los ejes del avión son los de siempre (nariz −X, ala derecha +Y, arriba +Z).
- Compila sin avisos (`make clean && make`), los seis tests pasan y el programa arranca informando el avión.

**La tecla `X` ya no cambiaba nada a la vista, y se sacó (decisión 20).** Con el avión de primitivas se notaba en la nariz y la cola, un cono estirado de forma NO uniforme (decisión 17 del P09). El S-211 tiene escala **uniforme**: `M = s·R` y la matriz normal es `R/s`, que apuntan las normales hacia el mismo lado; después del `normalize` del shader dan lo mismo. La matriz normal se sigue usando **siempre**, porque es lo correcto en cualquier caso.

#### Cómo probarlo

```bash
make clean && make && ./bin/ogl-app
```

1. Al arrancar, la consola dice `avion : S-211 (models/s211/s211-v3.obj): 5 piezas, 5 materiales, 5310 triangulos (10242 con las copias de dos caras); mide 9.31 m = 0.931 u` (con el `.ac` decía 11 piezas y 5888 triángulos).
2. **Acercar la cámara:** con el **botón derecho** apretado, mover el mouse hacia arriba. Tiene que verse el S-211 blanco, con la cabina gris azulada y la nariz hacia donde vuela.
3. **Orbitar** con el botón izquierdo: de costado y desde abajo (la tobera negra en la cola). No tiene que haber agujeros.
4. **`V`**: normales como color (lila arriba, verde y rosado a los costados, sin manchas). Otra vez `V` vuelve a la luz.
5. **`U`**: la imagen de prueba sobre el avión (y el terreno). Otra vez `U` la saca.
6. **Flechas:** el avión se inclina y cabecea, y la luz sigue al sol.
7. **`T`**: en la Parte 2 solo avisaba; desde la Parte 4 recorre original, camuflaje y chapa.

#### Lo que sigue

La Parte 3 (la cabina transparente) **se descartó** (decisión 21, abajo): sigue la **Parte 4**, las apariencias de la tecla `T`.

### Parte 3 — La cabina transparente: descartada (23-dic)

Al revisarla apareció un problema: **el fuselaje está hueco debajo de la cabina** (no hay piso, asientos ni tablero; debajo de los vidrios solo están los marcos). Un rayo vertical que baja por los vidrios toca primero la panza, con la normal hacia abajo. Con los vidrios sacados a propósito, se ve el pasto a través del avión:

![La cabina sin los vidrios](docs-final/img/02-cabina-hueca-sin-vidrios.jpg)

Con el vidrio al 50 % la cabina se vería como un agujero. Se evaluaron rellenar el hueco (una segunda pasada con `glCullFace(GL_FRONT)` que pinta oscuro el interior, o un piso de primitivas) y se decidió **dejar los vidrios opacos** (decisión 21).

### Parte 4 — Las apariencias de la tecla `T` (23-dic)

**Qué se hizo:** la tecla `T` recorre **tres apariencias**, en este orden: **original, camuflaje y chapa** (`kAparienciasT`, en `main.cpp`; decisión 25). El camuflaje y la chapa cambian **solo la pintura** (decisión 24): el vidrio y la tobera quedan con el material del archivo.

Primero se armaron **seis juegos** y se compararon con capturas (abajo); después quedaron los tres que eligió el usuario. Los seis eran:

| Juego | Pintura (kd en sRGB; ks; ns) | Notas |
|---|---|---|
| **original** (al arrancar, decisión 22) | la del archivo: blanco | `kd` = rgb, `ks` = spec, `ns` = shi |
| ~~mate militar~~ (se sacó) | gris de baja visibilidad (0,52; 0,55; 0,58); 0,10; 8 | decisión 23: brillo débil y ancho, como el camuflaje del P09 |
| ~~metal~~ (se sacó) | gris metálico (0,56; 0,58; 0,61); 0,60; 64 | el "metal gris" del P09, sin la chapa |
| ~~colores por material~~ (se sacó) | rojo (material 1), verde (2), azul (3); 0,40; 32 | para depurar: se ve qué parte usa cada material |
| **camuflaje** (queda) | la textura de camuflaje × blanco; 0,10; 8 | con las (u, v) del modelo, una copia (escala 1) |
| **chapa** (queda) | el gris del metal ÷ el brillo medio de la chapa, × la chapa; 0,60; 64 | con las (u, v) del modelo, tres copias (escala 3: una cada ~3 m) |

**Qué es pintura** (`es_material_de_pintura`, en `Aircraft.cpp`): un material **opaco** (`trans` = 0) que **no es negro**. En el S-211 son pintura el 1 y el 3 (blancos) y el 2 (gris); quedan afuera el 4 (vidrio) y el 0 (tobera).

**La `U`** (imagen de prueba) tiene prioridad sobre la `T`, como en el P08.

#### Verificación

![Los seis juegos de la tecla T](docs-final/img/03-apariencias-tecla-t.jpg)

- Los seis juegos se ven y la consola informa cada uno.
- Con los **colores por material**: casi todo el avión es el material 1 (rojo); el 3 (azul) está en la deriva, el timón y los marcos de la cabina; el 2 (verde), en una pieza chica junto a la toma de aire.
- **El camuflaje** con las coordenadas del modelo se ve como una pintura de camuflaje creíble: manchas de buen tamaño, y las partes espejadas no se notan.
- **La chapa** da un metal con variaciones suaves; de lejos los remaches casi no se ven.
- **Mate y metal se parecen mucho de lejos.** El metal se distingue por el brillo, que aparece del lado del sol (en el lomo y la cabina). Además, el gris del vidrio queda cerca del gris de los dos, así que la cabina resalta menos que en el original.
- Compila sin avisos y los seis tests pasan.

---

## T9 — La arquitectura de la filmina, completa

Las decisiones están arriba (29 a 38). Lo que faltaba, caja por caja, está en `Arquitectura-Proyecto.md` ("Revisión del 24-dic"). Las partes van en el orden de la decisión 38; cada una deja el programa **igual**.

### Parte 1 — Las carpetas por capa (24-dic)

**Qué se hizo:** los 36 archivos de `src/core/` se movieron con `git mv` a cuatro carpetas, una por capa de la filmina (decisión 29). **No cambió el código:** solo los `#include` (ahora llevan la carpeta), el `Makefile` y las rutas en comentarios y documentos.

```
src/
├── main.cpp            capa de aplicación (decisión 37)
├── sistemas/           CameraSystem, InputHandler
│   └── escena/         Aircraft, Terrain, Skybox, DiaNoche, Curvatura
├── infraestructura/    ResourceManager, LectorOBJ, Shader, Mesh, Texture, Primitives
└── datos/              FlightData, CameraData, CameraCommand, Iluminacion, Material,
                        RenderItem, MeshData, ShaderSource, ModeloOBJ
```

| Qué | Qué cambió |
|---|---|
| Los 36 fuentes | De `src/core/` a su carpeta, con `git mv` (git los ve como renombres y conserva su historia). |
| Los `#include` (67, en 34 archivos) | `"core/Mesh.h"` → `"infraestructura/Mesh.h"`, `"core/Terrain.h"` → `"sistemas/escena/Terrain.h"`, etc. Los comentarios de al lado quedaron en su columna de antes. |
| `Makefile` | `LIB_DIRS` con las cuatro carpetas, como sugiere la guía del P02 ("sólo hay que agregar el subdirectorio de los módulos a la variable LIB_DIRS"). Los `.o` siguen todos en `build/`: dos fuentes no pueden llamarse igual. |
| Comentarios | Los comandos de compilación al principio de cada test (el de `test_rm`, además, estaba incompleto desde el S-211: le faltaban `LectorOBJ.cpp` y `-I./third_party/tinyobjloader`), `CameraSystem.h` y `curvatura.glsl`. |
| Documentos | `README.md` (el árbol, los comandos de los tests y un aviso sobre las rutas viejas), `docs-ia/` (los comandos y la tabla de módulos con su carpeta) y este archivo (en T4, las rutas de hoy). Los apuntes de los prácticos (P01 a P09) quedan con las rutas de entonces. |

**Los `#include` muestran las capas.** Como cada uno lleva su carpeta, la regla de la filmina se puede revisar con `grep`:

- **Ningún sistema incluye a otro sistema**, y ni los datos ni la infraestructura incluyen un sistema. ✔
- Quedan cuatro lugares donde algo de abajo incluye más de lo que debería; los arreglan las partes siguientes:
  - `datos/Iluminacion.h` → `infraestructura/Shader.h`: el envío de los uniforms pasa al `Renderer` (Parte 2);
  - `datos/RenderItem.h` → `infraestructura/Mesh.h` y `Texture.h`: solo guarda punteros, alcanza con declarar las clases (Parte 4);
  - `datos/FlightData.h` → `dlfdm/defines.h`: `to_world` pasa a la clase `FDM` (Parte 4);
  - `infraestructura/Texture.cpp` → `ResourceManager.h`, solo por `ImageData`: va a su propio encabezado (Parte 4).

#### Verificación

- Compila sin avisos (`make clean && make`), con los mismos 23 objetos.
- **Los 23 objetos (`build/*.o`) son idénticos byte a byte a los de antes de la mudanza:** el código de máquina de cada módulo no cambió.
- El ejecutable sí cambia de bytes, pero solo porque el enlazador recibe los objetos en otro orden (ahora van por carpeta): **enlazando los objetos nuevos en el orden viejo sale idéntico byte a byte** al de antes. Es la prueba de que la mudanza no cambió nada del programa (no hacen falta capturas).
- Los seis tests pasan con las rutas nuevas.

#### Cómo probarlo

```bash
make clean && make && ./bin/ogl-app   # se ve y anda igual que antes
git status                            # los 36 renombres: "renamed: src/core/X -> src/.../X"
```

Los comandos de los tests (con las rutas nuevas) están en `README.md` y en `docs-ia/Verificacion-visual.md`.

**Para commitear:** los renombres ya están en el índice (*staged*: los hizo `git mv`); los cambios de los `#include` y lo demás, no. Con `git add -A` (o `git commit -a`) entra todo junto.
