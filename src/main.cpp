// -----------------------------------------------------------------------------
// main.cpp — la aplicación (Prácticos 04 a 09 y proyecto final)
//
// Lo nuevo del proyecto final, T4 (el modelo del S-211), Parte 2 — el AVIÓN
// NUEVO EN PANTALLA (decisiones 5, 10, 17 a 19 y 26 a 28 de ProyectoFinal-Decisiones.md):
//   1. El avión es el modelo poligonal de la cátedra: el ResourceManager lo lee
//      del .obj + .mtl (load_model_obj, con LectorOBJ y TinyOBJLoader) y
//      Aircraft::init lo recibe ya leído. El avión de primitivas se reemplazó
//      (decisión 10).
//   2. Mide su largo REAL, 9,31 m (kLargoS211 / kMetrosPorUnidad = 0,931 u;
//      decisión 5). Aircraft lo lleva de los ejes del archivo a los del avión
//      con una sola matriz local.
//   3. Cada pieza (5: una por material) se dibuja con el material del archivo
//      (decisión 19). La cabina queda OPACA (decisión 21).
//   4. Teclas: U (la imagen de prueba, ahora con las coordenadas de textura del
//      modelo) y V (normales como color) siguen igual. T (Parte 4) recorre
//      original, camuflaje y chapa (decisiones 22, 24 y 25); el camuflaje y la
//      chapa cambian solo la pintura. Se SACÓ la X
//      (decisión 20): con el S-211, de escala uniforme, M y la matriz normal
//      dan la misma normal y la tecla no cambiaba nada.
//
// Lo nuevo del Práctico 09, opcional 3 — la CURVATURA DE LA TIERRA (decisiones
// 42 a 47; módulo Curvatura):
//   1. Solo VISUAL: el FDM sigue volando sobre una Tierra plana. Se curva lo
//      que se dibuja: la malla del terreno (terreno.vs) y el suelo continuado
//      (fondo.fs), con la MISMA esfera de radio R, tangente al suelo debajo
//      del ojo. Al subir, el horizonte baja (~2,3° a 5 km).
//   2. R viaja en luz.radio_tierra (uniform uRadioTierra), como el halo o la
//      gamma: lo usan dos programas que tienen que coincidir.
//   3. Tecla F1 (decisión 46): real (6371 km) / sin curvatura (la Tierra plana
//      de antes) / exagerada (50 veces más chica, para verificar). La consola
//      dice cuánto baja el horizonte a la altura del ojo.
//   4. Las cuentas: en C++ en el módulo Curvatura (con su test), y en GLSL en
//      curvatura.glsl, un segundo archivo común que se pega en el fragment
//      shader del fondo y en el VERTEX shader del terreno (ver las listas de
//      archivos más abajo).
//
// Lo nuevo del Práctico 09, opcional — el CICLO DÍA/NOCHE (los 4 pasos;
// módulo DiaNoche, decisiones 25 a 41):
//   1. La HORA es un ángulo (0° sale, 90° mediodía, 180° se pone): el sol gira
//      alrededor de un eje HORIZONTAL, por un recorrido que pasa por el sol
//      pintado del cubemap (a las 16:00, la hora con la que arranca).
//   2. El COLOR del sol cambia con su altura (el aire atenúa más el azul): más
//      cálido y más débil cerca del horizonte, y APAGADO debajo de él.
//   3. Teclas: D = reloj (detenido / normal: un día en 2 min / rápido: 30 s),
//      O/P = atrasar/adelantar la hora 20 min (en la Parte 2 bajaban/subían el
//      sol), H = la hora del sol pintado. La hora se ve en el título.
//   4. Paso 2, LA NOCHE (decisión 28): el BRILLO DEL CIELO (1 de día, ~4 %
//      azulado de noche, con el crepúsculo entre +6° y -12°) multiplica al
//      cielo (fondo.fs), a la niebla y a la luz ambiente (acá); y de noche la
//      luz directa es la LUNA LLENA, opuesta al sol (~8 %, azulada).
//   5. Paso 3, EL CREPÚSCULO (decisiones 29 y 32 a 34): alrededor de la puesta
//      (y de la salida) el cielo se mezcla hacia un degradé naranja rosado ->
//      azul oscuro (fondo.fs; lo arma el Skybox), con un peso de 0 a 0,8
//      (DiaNoche::peso_crepusculo). La niebla se mezcla ACÁ hacia el horizonte
//      de ese degradé con el mismo peso: sin franja. Tecla A: con / sin
//      crepúsculo, para comparar con el paso 2.
//   6. Paso 4, LAS ESTRELLAS (decisiones 30 y 35 a 41): acá se
//      calcula cuánto se ven (DiaNoche::peso_estrellas: 0 con el sol a -6°, 1
//      desde -12°) y el giro del cielo (DiaNoche::giro_estrellas: giran con el
//      sol), y se envían a fondo.fs (uEstrellas, uGiroEstrellas). Las dibuja
//      el shader. Tecla Z: con / sin estrellas.
//
// Lo nuevo del Práctico 09, opcional — el HALO DEL SOL:
//   1. En el cielo, un disco de 2° (el sol real mide 0,53°) y un resplandor
//      alrededor de la dirección de la LUZ (fondo.fs). Sigue a la luz con O/P;
//      el sol pintado del cubemap, no (es parte de la foto).
//   2. La bruma se aclara cuando se mira hacia el sol (color_niebla, código
//      común): en el suelo lejano y en el cielo del horizonte por igual.
//   3. Tecla Y (verificación): completo / solo el halo del cielo / sin halo.
//
// Lo nuevo del Práctico 09, Parte 5 — la CORRECCIÓN GAMMA:
//   1. Los shaders hacen las cuentas de la luz y de la niebla en LINEAL: pasan
//      cada color a lineal al entrar (a_lineal) y el resultado a sRGB al salir
//      (a_srgb), con pow 2,2 en el código común (decisión 11).
//   2. El color de la niebla se calcula en la CPU (promedio del horizonte del
//      cubemap, en sRGB): se pasa a lineal ACÁ, una vez por cuadro, antes de
//      enviarlo (luz.niebla_color).
//   3. Tecla C (verificación): corrección activa / apagada, para comparar la
//      misma vista con y sin ella.
//   4. Reajustes con la corrección activa (lo pide la guía): ambiente 0,1 y
//      sol 0,9 (decisión 18; antes 0,3 y 0,7) y visibilidad 10 km (decisión
//      19; antes 6 km).
//
// Lo nuevo del Práctico 09, Parte 4 — la NIEBLA EXPONENCIAL:
//   1. f = 1 - e^(-d/V) con una VISIBILIDAD V fija (kVisibilidad: 6 km; desde
//      la Parte 5, con la gamma, 10 km), en
//      lugar de la lineal (inicio y fin) de los Prácticos 07 y 08. La aplica el
//      código común al terreno, al suelo continuado y al avión.
//   2. El CIELO se funde con la niebla en los primeros 5,7° sobre el horizonte
//      (fondo.fs): desaparece la línea recta del horizonte del Práctico 08.
//   3. Tecla J (verificación): color de la niebla = horizonte del cielo / gris
//      / cielo sin niebla (como el P08). N sigue siendo niebla sí/no.
//   4. Al cambiar la altura (RePág/AvPág) se informa cuánta niebla tiene el
//      punto MÁS CERCANO del terreno (el de abajo): f = 1 - e^(-h/V).
//
// Lo nuevo del Práctico 09, Parte 3 — la AERONAVE ILUMINADA:
//   1. Cada pieza lleva un MATERIAL {kd, ks, ns} en su RenderItem en lugar del
//      color (kd = el color de antes; ks y ns según la apariencia). Se envía al
//      uniform struct uMaterial de aeronave.fs (dibujar_items).
//   2. La MATRIZ NORMAL G = (M^-1)^T de cada pieza se calcula en la CPU, una
//      vez por pieza, y viaja como uniform mat3 (dibujar_items).
//   3. Teclas de verificación: V (normales como color), X (M en lugar de la
//      matriz normal, para ver el error; se sacó en el proyecto final, decisión
//      20) y R (Phong / Blinn-Phong).
//
// Lo nuevo del Práctico 09, Parte 2 — el TERRENO ILUMINADO por el sol:
//   1. La malla del terreno y el suelo continuado se iluminan con el modelo de
//      Phong (iluminar_suelo, código común): kd = la textura, ks = 0.
//   2. El sol: por omisión, el sol PINTADO en el cubemap; O/P lo bajan/suben
//      (misma orientación, otra elevación) y H lo vuelve al pintado. (Desde el
//      ciclo día/noche, O/P mueven la HORA y H vuelve a la hora del pintado.)
//   3. Tecla B (verificación de la guía): con luz / sin luz / normal constante.
//   4. Las normales del terreno se corrigieron (Terrain.cpp y terreno.vs):
//      diferencias centrales también en el borde, y geomorphing de la normal.
//
// Lo nuevo del Práctico 09 (iluminación y niebla), Parte 1 — la iluminación como
// código COMPARTIDO entre shaders:
//   1. Cada fragment shader se arma con VARIOS archivos:
//        #version (la agrega Shader) + iluminacion.glsl (común) + el propio.
//      Acá se ve, al cargar cada programa, qué archivos usa.
//   2. Los parámetros de la luz y la niebla viven en UN SOLO LUGAR del lado de
//      la CPU: la instancia `luz` (struct Iluminacion). En cada cuadro se envía
//      a los TRES programas (terreno, aeronave y, por ParametrosFondo, el fondo)
//      junto con la posición del ojo en mundo (origen flotante).
//   3. La niebla sigue siendo la LINEAL del Práctico 08 (ahora en el código
//      común): la imagen tiene que salir igual que en el 08.
//
// Lo nuevo del Práctico 08 (texturas y cielo):
//   1. TEXTURAS: ResourceManager decodifica las imágenes (stb_image) y la clase
//      Texture las sube a la GPU (DSA, 4 etapas, mipmaps). Las texturas las
//      POSEE main; los RenderItem solo las apuntan (puntero no dueño).
//   2. TRES PROGRAMAS de shaders, uno por tipo de objeto: terreno (morph del
//      LOD + pasto), aeronave (color, chapa o imagen de prueba) y fondo (cielo +
//      suelo continuado, dentro del módulo Skybox).
//   3. EL FONDO (Skybox) se dibuja AL ÚLTIMO (método b: z = w, GL_LEQUAL).
//   4. Teclas de verificación: U (imagen de prueba), T (apariencia del avión:
//      camuflaje / metal gris / colores; con el S-211: original / camuflaje /
//      chapa, proyecto final, decisión 25),
//      I (mipmaps: con / sin / trampa), K (cielo cubemap / degradé), G (suelo
//      continuado), 1 (solo el nivel fino del LOD), RePág/AvPág (altura sobre
//      el terreno, para medir la banda del problema de la altitud).
//
// Historia (Práctico 06): FDM, game loop e input.
//
// Escena con la aeronave (Práctico 04) + cámara orbital (Práctico 05) cuyo
// movimiento ahora lo dicta el modelo de dinámica de vuelo (dlfdm), con el
// teclado controlando los cuatro mandos.
//
// Lo nuevo del Práctico 06:
//   1. GAME LOOP con PASO FIJO + ACUMULADOR: el FDM necesita un paso pequeño y
//      constante (dt = 1/120 s) para que el error de integración no se acumule,
//      mientras que los cuadros dependen de la máquina. Se acumula el frame_dt
//      (con tope 0.25 s para cortar la divergencia) y se consume a pasos
//      enteros.
//   2. TECLADO en InputHandler: los cuatro mandos por polling, con RAMPAS.
//   3. FDM en el loop: update() adentro del while interno y getState() una vez
//      por cuadro; to_world() lleva la salida NED a coordenadas de la escena.
//
// NOTA de escala: el FDM trabaja en SI (metros, m/s) y el avión está a ~5000 m;
// la cámara lo orbita (el objetivo sigue su posición), así que el tamaño en
// pantalla no depende de esa magnitud. El avión mide 0,931 u (el S-211 real,
// 9,31 m; hasta el P09, el de primitivas medía 1 u).
//
// IMPORTANTE: este main.cpp NO posee recursos de OpenGL (no hay glDelete*).
// -----------------------------------------------------------------------------

#include <algorithm>        // std::min, std::max (tope del acumulador, altura extra)
#include <array>            // std::array (las 6 caras del cubemap)
#include <cmath>            // std::atan, std::floor, std::round, std::exp (niebla, P09), std::pow (gamma, P09)
#include <cstdlib>          // EXIT_FAILURE, EXIT_SUCCESS
#include <exception>        // std::exception
#include <initializer_list> // los for sobre listas entre llaves (la línea de la curvatura, P09)
#include <iomanip>          // std::fixed, std::setprecision: números con un decimal (curvatura, P09)
#include <iostream>         // std::cout, std::endl, std::cerr
#include <set>              // std::set (para contar mallas distintas)
#include <sstream>          // std::ostringstream: la hora y la altura del sol en una línea (día/noche, P09)
#include <stdexcept>        // std::runtime_error: un programa de shaders que no compila (P09)
#include <string>           // std::string
#include <utility>          // std::pair
#include <vector>           // std::vector

#include <glm/glm.hpp>                         // glm::vec3, mat4, inverse, degrees: posiciones, matrices y ángulos

#include <glad/gl.h>        // Funciones de OpenGL (cargador de extensiones)
#include <GLFW/glfw3.h>     // Gestión de ventana y contexto OpenGL

// dlfdm: modelo de dinámica de vuelo (Práctico 06)
#include <dlfdm/defines.h>                     // tipos del FDM: AircraftState, AircraftParameters, TrimPoint
#include <dlfdm/fdmsolver.h>                   // dlfdm::FDMSolver: integra el movimiento del avión
#include <dlfdm/models/aircraft/jettrainer.h>  // dlfdm::jettrainer: los datos del avión (jet de entrenamiento)

#include "core/Aircraft.h"                     // Aircraft: el avión (el modelo del S-211 en la escena)
#include "core/CameraSystem.h"                 // CameraSystem: la cámara que sigue al avión
#include "core/Curvatura.h"                    // ModoCurvatura, radio_tierra, el horizonte (P09, opcional 3)
#include "core/DiaNoche.h"                     // DiaNoche: el reloj del día y el sol que gira (P09, opcional)
#include "core/FlightData.h"                   // FlightData y to_world: pasar el estado del FDM a la escena
#include "core/Iluminacion.h"                  // Iluminacion: sol y niebla de la escena, un solo lugar (P09)
#include "core/InputHandler.h"                 // InputHandler: teclado (mandos) y mouse (cámara)
#include "core/ResourceManager.h"              // ResourceManager: carga shaders e imágenes desde assets/
#include "core/Shader.h"                       // Shader: los programas "terreno" y "aeronave"
#include "core/Skybox.h"                       // Skybox: el fondo (cielo + suelo continuado)
#include "core/Terrain.h"                      // Terrain: el terreno con LOD (geometry clipmaps)
#include "core/Texture.h"                      // Texture: pasto, imagen de prueba, chapa y camuflaje

// Datos básicos de la ventana
static const char* kWindowTitle     = "Práctico 09 - Iluminación y niebla"; // Título
static constexpr int kWindowWidth   = 800;  // Ancho inicial en píxeles
static constexpr int kWindowHeight  = 600;  // Alto inicial en píxeles
static constexpr int kGLVerMajor    = 4;    // Versión mayor de OpenGL pedida
static constexpr int kGLVerMinor    = 6;    // Versión menor de OpenGL pedida

// Ruta de los recursos del proyecto (relativa a donde se ejecuta el binario)
static const char* kAssetsRoot = "./assets";

// Paso FIJO del FDM (debe coincidir con el que usa el solver: 1/120 s).
static constexpr double kFdmDt = 1.0 / 120.0;

// ESCALA GLOBAL (Práctico 07): 1 unidad de escena = 10 m. El terreno, sus
// alturas y la posición del FDM se llevan a unidades de escena dividiendo por
// este valor. (El avión de primitivas medía 1 u, ~10 m; el S-211, su largo real.)
static constexpr float kMetrosPorUnidad = 10.0f;

// Proyecto final, Parte 4: las APARIENCIAS que recorre la tecla T, en orden.
// Arranca con la primera, la ORIGINAL del archivo (decisión 22). El camuflaje y
// la chapa cambian solo la pintura (decisión 24, en Aircraft). Se probaron
// también un mate militar, un metal liso y colores por material, y quedaron
// solo estas tres (decisión 25).
struct AparienciaT {
    AparienciaAvion modo;     // qué juego (Aircraft.h)
    const char*     nombre;   // para la consola
};
static constexpr AparienciaT kAparienciasT[] = {
    {AparienciaAvion::Original,  "original (los materiales del archivo)"},
    {AparienciaAvion::Camuflaje, "camuflaje"},
    {AparienciaAvion::Chapa,     "chapa (metal gris)"},
};
static constexpr int kCantidadAparienciasT =
    static_cast<int>(sizeof(kAparienciasT) / sizeof(kAparienciasT[0]));

// Proyecto final (decisión 5): el LARGO REAL del S-211, de la nariz a la cola
// (dato de la cátedra, Final/Proyecto_Final-2.pdf). El avión de la escena mide
// kLargoS211 / kMetrosPorUnidad = 0,931 u.
static constexpr float kLargoS211 = 9.31f;   // [m]

// Práctico 08: TAMAÑO DE UNA TESELA del terreno (una copia de la textura del
// pasto), en unidades de escena: 5 u = 50 m (la referencia de la guía: 40
// teselas sobre 2 km). Tiene que dividir EXACTO a Terrain::kPeriodoUV (5120 u):
// 5120 / 5 = 1024 teselas por período. Con un pasto de 256 texels, cada texel
// cubre 50 m / 256 ≈ 0,2 m.
static constexpr float kTamTesela = 5.0f;

// Práctico 08: cuánto sube/baja el avión respecto del terreno con RePág/AvPág
// (para medir la "banda" del problema de la altitud sin tener que pilotear).
static constexpr float kPasoAltura = 10.0f;   // u (= 100 m) por pulsación

// Práctico 09: cuánto mueven el sol las teclas O/P. En la Parte 2 movían la
// ELEVACIÓN de a 5°, entre 0° (horizonte) y 90° (cenit), y no lo dejaban bajar
// del horizonte: Phong no tiene sombras y el sol iluminaría desde abajo. Desde
// el ciclo día/noche (opcional) mueven la HORA: 5° del recorrido = 20 minutos,
// sin topes (después de las 23:40 vienen las 0:00). Ya puede pasar debajo del
// horizonte porque de noche se APAGA (DiaNoche::color_sol); desde el paso 2,
// de noche ilumina la luna, que está arriba (DiaNoche::luz_directa).
static constexpr float kPasoSol = 5.0f;   // grados del recorrido por pulsación (= 20 min)

// Variables globales para guardar el último error reportado por GLFW
static int glfw_error_code{};
static std::string glfw_error_str{};

// Contexto que se cuelga de la ventana (glfwSetWindowUserPointer) para que las
// funciones callback (que son libres, no métodos) puedan llegar a los objetos
// de la aplicación. Guarda la cámara (para el redimensionado) y los toggles
// discretos (pausa / wireframe) que cambian por eventos de teclado.
struct AppContext {
    CameraSystem* camara = nullptr;
    bool paused    = false;
    bool wireframe = false;
    bool colores_niveles = false;   // L: un color por nivel del clipmap
    bool morph = true;              // M: geomorphing de los clipmaps (etapa 2)
    bool niebla = true;             // N: niebla on/off (P07 mejora leve; P09 Parte 4: exponencial)
    // --- Práctico 08 ---
    bool  textura_prueba = false;   // U: imagen de prueba en el avión y el terreno (Parte 3)
    int   apariencia_avion = 0;     // T: la apariencia del avión (0 = original, decisión 22; ver kAparienciasT)
    int   modo_mipmap = 0;          // I: 0 con mipmaps, 1 sin mipmaps, 2 "la trampa"
    bool  cielo_degrade = false;    // K: cielo con cubemap (false) o degradé 1D (true)
    bool  suelo_continuado = true;  // G: suelo continuado en el fondo (Parte 5)
    bool  solo_nivel_fino = false;  // 1: solo el nivel fino del LOD (ventana como el P07)
    float altura_extra = 0.0f;      // RePág/AvPág: u que se BAJA el terreno (= sube el avión)
    // --- Práctico 09 ---
    int   modo_suelo = 0;           // B: 0 con luz, 1 sin luz (como el P08), 2 normal constante
    // D, O/P, H: el reloj del día (opcional día/noche). Es un puntero, como la
    // cámara: el objeto vive en main. (En la Parte 2, O/P/H cambiaban una
    // elevación guardada acá.)
    DiaNoche* dia = nullptr;
    bool  ver_normales  = false;    // V: el avión pinta su normal como color (Parte 3)
    bool  blinn_phong   = false;    // R: false = Phong (R·V), true = Blinn-Phong (N·H, ns x 4)
    int   modo_niebla   = 0;        // J: 0 color del horizonte, 1 gris, 2 cielo sin niebla (Parte 4)
    bool  gamma         = true;     // C: corrección gamma activa (lo correcto) / apagada (Parte 5)
    int   modo_halo     = 0;        // Y: 0 completo (halo + bruma hacia el sol), 1 solo el halo
                                    //    del cielo, 2 sin halo (opcional "halo del sol")
    bool  crepusculo    = true;     // A: con el tinte del crepúsculo (día/noche, paso 3) / sin él
                                    //    (el atardecer del paso 2, para comparar)
    bool  estrellas     = true;     // Z: con estrellas de noche (día/noche, paso 4) / sin ellas
    // P09 (opcional 3): la curvatura de la Tierra (decisión 46).
    ModoCurvatura curvatura = ModoCurvatura::Real;   // F1: real / sin curvatura / exagerada (x50)
    float altura_ojo = 0.0f;        // altura del ojo sobre el suelo (u) en el último cuadro: para el
                                    // informe de F1 (el callback de teclado no ve la cámara)
};

// P09 (día/noche): la hora y la altura del sol en una línea, para la consola
// (teclas D, O/P y H). Por ejemplo: "15:40, sol a 24.8 grados".
// Paso 2: más qué luz ilumina (el sol o la luna) y cuánto queda del brillo
// del cielo, cuando ya no está entero. Por ejemplo:
//   "18:20, sol a -5.2 grados (de noche: ilumina la luna, a 5.2 grados); cielo al 37 %"
// Paso 3: y cuánto tinte del crepúsculo hay, cuando hay. Por ejemplo:
//   "17:40, sol a 4.8 grados; cielo al 99 %; crepusculo al 41 %"
// Paso 4: y cuánto se ven las estrellas, cuando se ven. Por ejemplo:
//   "18:40, sol a -10.2 grados (de noche: ...); cielo al 7 %; crepusculo al 10 %; estrellas al 78 %"
static std::string describir_sol(const DiaNoche& dia)
{
    // round(x·10)/10: se muestra con un decimal, 24.8 y no 24.8047. Los
    // tramos se eligen con la elevación SIN redondear (la que usa DiaNoche).
    const float elev = dia.elevacion_sol();
    const float e    = std::round(elev * 10.0f) / 10.0f;
    std::ostringstream texto;
    texto << hora_texto(dia.hora()) << ", sol a " << e << " grados";
    if (dia.luz_de_luna()) {
        // El sol ya se apagó: ilumina la luna, a la misma altura del otro
        // lado. Entre -1° y -3° todavía se está encendiendo (sale o se pone).
        texto << " (de noche: ilumina la luna, a " << -e << " grados"
              << (elev > -3.0f ? ", que se esta encendiendo o apagando)" : ")");
    } else if (elev < 1.0f) {
        texto << " (el disco cruza el horizonte: el sol se apaga o se enciende)";
    }
    // El brillo del cielo, como el promedio de los tres canales en %. Solo si
    // ya no está entero (con el sol a 6° o más arriba vale 100 %).
    const glm::vec3 b = dia.brillo_cielo();
    const long cielo  = std::lround((b.r + b.g + b.b) / 3.0f * 100.0f);
    if (cielo < 100) {
        texto << "; cielo al " << cielo << " %";
    }
    // Paso 3: cuánto se mezcla el cielo hacia el degradé del crepúsculo, en %
    // (de 0 a 80). Solo si hay algo de tinte. Es el peso de la HORA: con la
    // tecla A apagada no se aplica, pero se informa igual.
    const long crep = std::lround(dia.peso_crepusculo() * 100.0f);
    if (crep > 0) {
        texto << "; crepusculo al " << crep << " %";
    }
    // Paso 4: cuánto se ven las estrellas, en % (de 0 a 100). Solo si se ve
    // alguna. Como el crepúsculo, es el de la HORA: se informa aunque la tecla
    // Z las tenga apagadas.
    const long estrellas = std::lround(dia.peso_estrellas() * 100.0f);
    if (estrellas > 0) {
        texto << "; estrellas al " << estrellas << " %";
    }
    return texto.str();
}

// P09 (opcional 3): un número con UN decimal, como texto ("2.3", "1.0"), para
// la consola. Se arma aparte, en un ostringstream, para no cambiar el formato
// de std::cout (std::fixed queda pegado al stream y afectaría a todo lo demás).
static std::string un_decimal(float x)
{
    std::ostringstream texto;
    texto << std::fixed << std::setprecision(1) << x;
    return texto.str();
}

// P09 (opcional 3): el modo de la curvatura y cuánto baja el horizonte con el
// ojo a `altura_ojo` unidades sobre el suelo, en una línea (tecla F1). Ejemplo:
//   "REAL (R = 6371 km): con el ojo a 4992 m sobre el suelo, el horizonte baja 2.3 grados y esta a 252 km"
static std::string describir_curvatura(ModoCurvatura modo, float altura_ojo)
{
    std::ostringstream texto;
    const float R    = radio_tierra(modo);
    const long  R_km = std::lround(R * kMetrosPorUnidad / 1000.0f);   // u -> m -> km
    switch (modo) {
        case ModoCurvatura::Real:
            texto << "REAL (R = " << R_km << " km)";
            break;
        case ModoCurvatura::Sin:
            texto << "SIN curvatura (la Tierra plana de antes): el horizonte queda a la altura del ojo";
            return texto.str();
        case ModoCurvatura::Exagerada:
            texto << "EXAGERADA (R = " << R_km << " km, 50 veces mas chica: para verificar)";
            break;
    }
    // Con el ojo a esa altura, el horizonte: el ángulo con un decimal y la
    // distancia en km enteros.
    if (altura_ojo <= 0.0f) {
        texto << ": con el ojo en el suelo, el horizonte queda a su altura";
        return texto.str();
    }
    texto << ": con el ojo a " << std::lround(altura_ojo * kMetrosPorUnidad)
          << " m sobre el suelo, el horizonte baja "
          << un_decimal(horizonte_depresion_grados(altura_ojo, R)) << " grados y esta a "
          << std::lround(horizonte_distancia(altura_ojo, R) * kMetrosPorUnidad / 1000.0f) << " km";
    return texto.str();
}

// Práctico 08: ubicaciones de los uniforms "por pieza" de un programa. Se buscan
// UNA vez (con Shader::loc) y se usan en cada draw call. Las que un programa no
// tiene quedan en -1: glProgramUniform* con ubicación -1 no hace nada.
// Práctico 09 (Parte 3): el color pasa a ser el MATERIAL (kd, ks, ns) y se
// agrega la MATRIZ NORMAL. Qué usa cada programa:
//   aeronave: kd/ks/ns -> uMaterial.kd/.ks/.ns (uniform struct); normal ->
//             uNormalMatrix.
//   terreno : kd -> uColor (el color plano de depuración, tecla L); sin ks/ns
//             (el material del suelo está fijo en iluminar_suelo) y SIN matriz
//             normal: su modelo es solo una traslación, la normal local ya es
//             la de mundo (decisión 8).
struct UniformsPieza {
    int modelo = -1, usar_textura = -1, escala_uv = -1, morph = -1;
    int kd = -1, ks = -1, ns = -1;   // P09: el material de la pieza
    int normal = -1;                 // P09: la matriz normal (mat3)
};

// Práctico 08: uniforms de la CÁMARA de un programa: iguales para todas las
// piezas, se suben una vez por cuadro. Con glProgramUniform* cada programa
// tiene SUS PROPIOS uniforms aunque se llamen igual, por eso se buscan y se
// envían por separado a cada uno. (Práctico 09: los de la niebla salieron de
// acá; ahora son parte de los uniforms de la escena del código común, ver
// UniformsIluminacion en Iluminacion.h.)
struct UniformsEscena {
    int proyeccion = -1, vista = -1;
};

static UniformsEscena buscar_uniforms_escena(const Shader& shader)
{
    UniformsEscena u;
    u.proyeccion    = shader.loc("uProjection");
    u.vista         = shader.loc("uView");
    return u;
}

// Práctico 08: dibuja una lista de RenderItem con un programa. Por cada item
// sube sus uniforms, conecta su textura (si tiene) a la unidad 0 y emite UN
// draw call. Es el bucle que antes estaba en main, ahora reutilizado por los
// dos programas (terreno y aeronave).
//
// Práctico 09 (Parte 3): envía también el MATERIAL y la MATRIZ NORMAL.
// (Hasta el proyecto final, la tecla X mandaba la parte 3x3 de M en lugar de la
// matriz normal, para ver el error que pide la guía del P09. Se sacó con el
// S-211, decisión 20: su escala es uniforme y las dos daban la misma normal.)
static void dibujar_items(const Shader& shader, const UniformsPieza& u,
                          const std::vector<RenderItem>& items)
{
    shader.use();
    for (const RenderItem& item : items) {
        shader.set_uniform(u.modelo, item.model);
        // MATRIZ NORMAL, en la CPU y UNA vez por pieza (decisión 8 del P09):
        // solo depende de M, así que calcularla acá cuesta una inversa 3x3 por
        // pieza y por cuadro (5 con el S-211); en el vertex shader sería una
        // por VÉRTICE. Se usa la parte 3x3 de M (glm::mat3(M)): una normal es
        // una DIRECCIÓN y la traslación no la afecta. Solo si el programa la
        // usa (el terreno no).
        //   - Rotación pura: G = M, porque la inversa de una rotación es su
        //     transpuesta.
        //   - Escala UNIFORME s (el S-211): G = R/s, la misma dirección que
        //     M = s·R; el shader normaliza y da lo mismo.
        //   - Escalado NO uniforme (hoy ninguna pieza lo tiene; en el P09 lo
        //     tenían la nariz y la cola del avión de primitivas, un cono
        //     estirado con S(r, h, r)): G escala por 1/r y 1/h, al REVÉS que M,
        //     y eso mantiene la normal perpendicular. Por eso se usa SIEMPRE G:
        //     es lo correcto en cualquier caso, también si mañana se agrega una
        //     pieza estirada (por ejemplo, un aro del circuito).
        if (u.normal != -1) {
            const glm::mat3 m3 = glm::mat3(item.model);
            shader.set_uniform(u.normal, glm::transpose(glm::inverse(m3)));
        }
        // Material (P09): kd es el color de antes; ks y ns solo los usa el avión.
        shader.set_uniform(u.kd, item.material.kd);
        shader.set_uniform(u.ks, item.material.ks);
        shader.set_uniform(u.ns, item.material.ns);
        shader.set_uniform(u.morph, item.morph);
        shader.set_uniform(u.escala_uv, item.escala_uv);
        if (item.textura != nullptr) {
            item.textura->bind(0);                    // unidad 0 = layout(binding = 0)
            shader.set_uniform(u.usar_textura, 1);
        } else {
            shader.set_uniform(u.usar_textura, 0);    // color plano
        }
        glBindVertexArray(item.mesh->vao());
        glDrawElements(GL_TRIANGLES, item.mesh->count(), GL_UNSIGNED_INT, nullptr);
    }
    glBindVertexArray(0);
}

// Módulo positivo en double (para acotar coordenadas de mundo grandes).
// Resto de x / periodo, SIEMPRE en [0, periodo), también para x negativos
// (std::fmod devolvería un resto negativo). Ejemplo con periodo 5120:
// -1000 -> floor(-0.20) = -1 -> -1000 + 5120 = 4120. Es la MISMA cuenta que la
// lambda `modulo` de Terrain::recalcular_vertices (explicada ahí en detalle):
// malla y suelo continuado tienen que usar el mismo origen de las (u, v).
static double modulo_positivo(double x, double periodo)
{
    return x - periodo * std::floor(x / periodo);
}

static void error_callback(int error, const char *description);
static void framebuffer_size_callback(GLFWwindow* window,
                                      int width, int height);
static void key_callback(GLFWwindow* window, int key, int scancode,
                         int action, int mods);
static void processInput(GLFWwindow *window);
static void print_gl_version(void);

int main()
{
    glfwSetErrorCallback(error_callback);

    if (!glfwInit()) {
        std::cout << "GLFW initialization failed! - GLFW("
                  << glfw_error_code << "): " << glfw_error_str << std::endl;
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, kGLVerMajor);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, kGLVerMinor);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // MSAA: suaviza los bordes de las figuras (sin esto titilan/escalonan al
    // moverse). El framebuffer se crea con 4 muestras por pixel.
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(kWindowWidth,
                                          kWindowHeight,
                                          kWindowTitle, nullptr, nullptr);
    if (window == nullptr) {
        glfwTerminate();
        std::cout << "GLFW window creation failed! - GLFW("
                  << glfw_error_code << "): " << glfw_error_str << std::endl;
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(window);
    glfwSetWindowPos(window, 80, 60);   // asegura que la ventana quede visible en pantalla

    if (!gladLoadGL(glfwGetProcAddress)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        std::cout << "GLAD initialization failed!" << std::endl;
        return EXIT_FAILURE;
    }

    print_gl_version();
    glfwSwapInterval(1);   // 1 = vsync (los cuadros siguen el refresco del monitor)

    try {
        ResourceManager resources(kAssetsRoot);
        // Práctico 08: un programa por tipo de objeto (las guías 08 y 09
        // proponen shaders separados para el terreno, el fondo y la aeronave).
        // Práctico 09 (Parte 1): cada etapa es una LISTA de archivos, que se
        // pegan en ese orden. Los tres fragment shaders llevan ADELANTE el
        // código común (iluminacion.glsl): la misma luz y la misma niebla para
        // los tres. Los vertex shaders eran de un solo archivo.
        // P09, opcional 3 (la curvatura): un SEGUNDO archivo común,
        // curvatura.glsl (el radio de la Tierra y sus cuentas), en el fragment
        // shader del fondo (el suelo continuado choca con la esfera) y en el
        // VERTEX shader del terreno (cada vértice baja y se inclina): los dos
        // usan la MISMA esfera y las MISMAS cuentas (decisión 42).
        const std::string kComun     = "shaders/iluminacion.glsl";
        const std::string kCurvatura = "shaders/curvatura.glsl";
        const ShaderSource& src_terreno = resources.load_shader_source(
            "terreno", {kCurvatura, "shaders/terreno.vs"}, {kComun, "shaders/terreno.fs"});
        const ShaderSource& src_aeronave = resources.load_shader_source(
            "aeronave", {"shaders/aeronave.vs"}, {kComun, "shaders/aeronave.fs"});
        const ShaderSource& src_fondo = resources.load_shader_source(
            "fondo", {"shaders/fondo.vs"}, {kComun, kCurvatura, "shaders/fondo.fs"});

        {
            Shader shader_terreno;
            Shader shader_aeronave;
            // Si un programa no compila, se LANZA una excepción (como hace
            // Skybox::init) en lugar de cerrar la ventana acá y salir con
            // return. Motivo (P09, al probar los mensajes de error): con el
            // return, la ventana y el CONTEXTO de OpenGL se destruían ANTES de
            // salir de este bloque, y después los destructores de los Shader
            // llamaban a glDeleteProgram sin contexto -> violación de segmento.
            // Con la excepción, al salir del bloque se destruyen primero los
            // Shader (con el contexto vivo) y recién en el catch se cierra la
            // ventana. El log del driver ya se imprimió en compile_from_source.
            if (!shader_terreno.compile_from_source(src_terreno) ||
                !shader_aeronave.compile_from_source(src_aeronave)) {
                throw std::runtime_error("un programa de shaders quedó vacío "
                                         "(ver el log de arriba); saliendo sin dibujar");
            }

            // Uniforms de cada programa (se buscan una vez). Los de la cámara y
            // la niebla son de la ESCENA (iguales para todas las piezas); los de
            // UniformsPieza cambian en cada draw call.
            UniformsPieza u_terreno;
            u_terreno.modelo       = shader_terreno.loc("uModel");
            u_terreno.kd           = shader_terreno.loc("uColor");      // P09: el kd plano (tecla L)
            u_terreno.usar_textura = shader_terreno.loc("uUsarTextura");
            u_terreno.morph        = shader_terreno.loc("uMorph");      // LOD (P07)
            UniformsPieza u_aeronave;
            u_aeronave.modelo       = shader_aeronave.loc("uModel");
            u_aeronave.usar_textura = shader_aeronave.loc("uUsarTextura");
            u_aeronave.escala_uv    = shader_aeronave.loc("uEscalaUV");
            // P09 (Parte 3): uniform de tipo STRUCT. Cada campo tiene su propia
            // ubicación y se busca con el nombre completo, con punto.
            u_aeronave.kd           = shader_aeronave.loc("uMaterial.kd");
            u_aeronave.ks           = shader_aeronave.loc("uMaterial.ks");
            u_aeronave.ns           = shader_aeronave.loc("uMaterial.ns");
            u_aeronave.normal       = shader_aeronave.loc("uNormalMatrix");
            // P09 (Parte 3, tecla V): normales como color (se envía una vez por cuadro).
            const int loc_ver_normales = shader_aeronave.loc("uVerNormales");
            const UniformsEscena ue_terreno  = buscar_uniforms_escena(shader_terreno);
            const UniformsEscena ue_aeronave = buscar_uniforms_escena(shader_aeronave);
            const int loc_tam_tesela = shader_terreno.loc("uTamTesela");
            // Práctico 09: los uniforms de la ESCENA (sol, ojo, niebla) del
            // código común, en cada programa. Se informa por consola cuántos usa
            // cada uno (desde la Parte 3 el avión los usa todos menos
            // uModoSuelo, que es solo del suelo).
            const UniformsIluminacion ul_terreno  = buscar_uniforms_iluminacion(shader_terreno, "terreno");
            const UniformsIluminacion ul_aeronave = buscar_uniforms_iluminacion(shader_aeronave, "aeronave");

            // P09 (Parte 4): NIEBLA EXPONENCIAL, f = 1 - e^(-d/V). La
            // VISIBILIDAD V es la distancia a la que la niebla llega al 63 %
            // (a 2V, 86 %; a 3V, 95 %). Decisión 12: V FIJA.
            //   - Tope por el tamaño del terreno: para que la niebla tape el
            //     borde del clipmap (que la guía pide al 92 %: L/2 >= 2,5·V),
            //     con L/2 = 2560 u (25,6 km) hace falta V <= 1024 u (~10 km).
            //   - Parte 4 (sin gamma): 600 u = 6 km; en el borde, 98,6 %.
            //   - Parte 5 (decisión 19): con la corrección gamma la niebla se
            //     mezcla en LINEAL y, con la misma V, se ve bastante más
            //     espesa: un poco de un color claro (la niebla) en lineal
            //     aclara mucho un color oscuro (el pasto) en la pantalla. Se
            //     reajustó con la corrección activa a 1000 u = 10 km, el MÁXIMO
            //     que permite el clipmap: en el borde, 1 - e^(-2560/1000) =
            //     92,3 % (justo lo que pide la guía; con la mezcla en lineal
            //     se percibe todavía más). Es la que deja el contraste del
            //     terreno más parecido al de la Parte 4 (medido a 0,2, 1,2 y
            //     3,2 km de altura; ver Practico09-Decisiones.md, Parte 5).
            // Su COLOR es el del horizonte del cielo (lo calcula el Skybox al
            // cargar el cubemap, más abajo); con la tecla J, un gris.
            const float     kVisibilidad = 1000.0f;              // u de escena (10 km)
            const glm::vec3 kNieblaGris  = glm::vec3(0.5f);      // tecla J: un color que NO es el del cielo

            // P09 (Parte 5): el exponente de la corrección gamma, para pasar a
            // lineal el color de la niebla en la CPU. Tiene que ser el MISMO
            // valor que GAMMA en iluminacion.glsl (los shaders convierten el
            // resto de los colores con ese).
            const float     kGamma       = 2.2f;

            // --- Escena: la aeronave (Práctico 04; proyecto final: el S-211) --
            // El ResourceManager LEE el modelo (C++ puro, con TinyOBJLoader:
            // texto -> una malla por material, con las caras de dos lados ya
            // resueltas) y Aircraft lo SUBE a la GPU y lo ubica: la escala real
            // y los ejes del avión (proyecto final, decisiones 5, 26 y 27).
            const ModeloOBJ& modelo_s211 =
                resources.load_model_obj("s211", "models/s211/s211-v3.obj");
            Aircraft avion;
            avion.init(modelo_s211, kLargoS211 / kMetrosPorUnidad);
            std::cout << "avion    : S-211 (models/s211/s211-v3.obj): "
                      << modelo_s211.piezas.size() << " piezas, "
                      << modelo_s211.materiales.size() << " materiales, "
                      << modelo_s211.triangulos_archivo << " triangulos ("
                      << modelo_s211.triangulos << " con las copias de dos caras); mide "
                      << kLargoS211 << " m = " << kLargoS211 / kMetrosPorUnidad
                      << " u (escala " << avion.escala() << " u por unidad del modelo)"
                      << std::endl;

            // --- FDM (Práctico 06) -----------------------------------------
            // FDMSolver es la CAJA NEGRA que resuelve el movimiento del avión
            // en el tiempo: integra numéricamente las ecuaciones de la dinámica
            // de cuerpo rígido (ΣF=m·a, ΣM=I·ω̇) para ir del estado actual al
            // siguiente, con Euler y paso fijo (x += ẋ·dt). En cada update():
            // (1) con la velocidad/actitud actuales y los comandos calcula las
            // fuerzas y momentos; (2) divide por masa/inercia -> aceleraciones;
            // (3) integra -> velocidades y luego posición/actitud; (4) guarda
            // el estado nuevo. No hace falta entender la física de adentro (es
            // de otra materia); solo qué pide y qué devuelve.
            // El solver se queda con una copia de los parámetros; el paso de
            // integración se fija en su construcción (1/120 s por defecto).
            dlfdm::AircraftParameters parametros = dlfdm::jettrainer::load_model();
            dlfdm::FDMSolver fdm(parametros);

            // Condición inicial de equilibrio (trim): estado Y comandos.
            // Es un par: el estado va al solver y los comandos al InputHandler.
            dlfdm::TrimPoint trim = dlfdm::jettrainer::get_trim_condition(
                dlfdm::jettrainer::TrimCondition::kISA5000TAS150);
            fdm.setState(trim.state);                 // estado -> solver
            // los comandos -> InputHandler (antes del loop, si no el avión se
            // descompensa solo en el primer cuadro)
            InputHandler input;
            input.set_controls(trim.controls);
            input.set_limits(parametros);

            // --- Escena: el terreno procedural (Práctico 07) ---------------
            // N=200 celdas, paso 2.5 u (25 m) -> 5 km de lado; amplitud de
            // relieve 20 u (el real es ~1/3). El terreno se ubica a una ALTITUD
            // FIJA en el mundo (no sigue al avión en vertical): a la altitud de
            // trim menos un despeje chico, así el avión vuela BAJO sobre él y,
            // con el elevador, puede descender hasta tocarlo. Semilla y
            // frecuencia fijan un relieve reproducible.
            const float kDespeje = 15.0f;   // u (~150 m) de vuelo sobre el terreno
            const float altura_terreno =
                -trim.state.inertial_position.z / kMetrosPorUnidad - kDespeje;
            // Práctico 07, LOD: GEOMETRY CLIPMAPS (etapa 1). 5 niveles de 128x128
            // celdas; el fino con paso 2.5 u (25 m) y cada nivel el doble ->
            // el más grueso cubre 128·2.5·16 = 5120 u (51 km de lado).
            Terrain terreno(128U, 2.5f, 5U, 20.0f, altura_terreno, 1337, 0.005f);
            terreno.init();

            std::cout << "terreno  : clipmap de " << terreno.niveles() << " niveles de "
                      << terreno.celdas() << "x" << terreno.celdas()
                      << " celdas, paso fino " << terreno.paso()
                      << " u; lado total " << terreno.extension()
                      << " u = " << terreno.extension() * kMetrosPorUnidad
                      << " m; el avion vuela a " << kDespeje << " u del suelo"
                      << std::endl;

            // --- Texturas (Práctico 08) -------------------------------------
            // 1) ResourceManager LEE y DECODIFICA (C++ puro). Las texturas 2D se
            //    cargan INVERTIDAS (flip = true): el archivo guarda primero la
            //    fila de arriba y OpenGL pone el (0,0) abajo. Las caras del
            //    cubemap NO se invierten (su convención tiene el origen arriba).
            const ImageData& img_pasto  = resources.load_image(
                "pasto", "textures/suelo/grass.png", true);
            const ImageData& img_prueba = resources.load_image(
                "prueba_uv", "textures/prueba/prueba_uv.png", true);
            const ImageData& img_chapa  = resources.load_image(
                "chapa", "textures/avion/chapa_color.jpg", true);
            const ImageData& img_camuflaje = resources.load_image(
                "camuflaje", "textures/avion/camuflaje.png", true);
            // Caras del cubemap en el orden de OpenGL: +X -X +Y -Y +Z -Z.
            // ACÁ es donde se cargan las 6 imágenes del cielo (antes de esta
            // línea no se leyó ningún archivo de textures/cielo/). load_image
            // recibe TRES cosas, igual que en las llamadas de arriba:
            //   1. la CLAVE: el nombre con el que el ResourceManager la guarda
            //      en su caché, para pedirla o liberarla después. Se arma como
            //      "cielo_" + nombre de la cara: "cielo_right", "cielo_left", ...
            //      El prefijo "cielo_" evita choques con otras claves (una cara
            //      llamada "top" o "back" es un nombre muy genérico).
            //   2. el ARCHIVO, relativo a assets/: "textures/cielo/right.png", ...
            //   3. flip = false: las caras del cubemap NO se invierten.
            // load_image devuelve una REFERENCIA a la imagen guardada en el
            // caché; se guarda su DIRECCIÓN (&) en el arreglo `caras`, que es lo
            // que recibe Skybox::init. Con la misma clave se liberan más abajo
            // (unload_image), una vez que el cubemap ya está en la GPU.
            const char* kCaras[6] = {"right", "left", "top", "bottom", "front", "back"};
            std::array<const ImageData*, 6> caras {};
            for (int i = 0; i < 6; ++i) {
                caras[static_cast<std::size_t>(i)] = &resources.load_image(
                    std::string("cielo_") + kCaras[i],
                    std::string("textures/cielo/") + kCaras[i] + ".png", false);
            }

            // 2) Texture las SUBE a la GPU. main es el DUEÑO de las texturas 2D;
            //    los RenderItem y el fondo solo las apuntan.
            Texture tex_pasto;            // trilineal + GL_REPEAT (Muestreo por omisión)
            tex_pasto.load_2d(img_pasto);
            Texture tex_pasto_trampa;     // "la trampa": niveles reservados SIN generar
            // load_2d(imagen, muestreo = Muestreo{}, generar_mipmaps = true,
            //         srgb = false): los tres últimos tienen valor por omisión.
            // Acá solo interesa cambiar el TERCERO (generar_mipmaps = false),
            // pero en C++ los argumentos van por POSICIÓN: para llegar al
            // tercero hay que escribir también el segundo. Muestreo{} es el
            // mismo valor por omisión (trilineal + repetición), escrito a mano;
            // no cambia nada respecto de tex_pasto. srgb queda en false.
            tex_pasto_trampa.load_2d(img_pasto, Muestreo{}, false);
            Texture tex_prueba;
            tex_prueba.load_2d(img_prueba);
            Texture tex_chapa;            // chapa CC0 (tiñe el gris del modo "metal gris")
            tex_chapa.load_2d(img_chapa);
            Texture tex_camuflaje;        // camuflaje (tools/generar_camuflaje.py)
            tex_camuflaje.load_2d(img_camuflaje);

            // 3) El fondo: cubo + cubemap + degradé + su programa. Calcula el
            //    color del horizonte y la dirección del sol MIENTRAS las caras
            //    siguen en memoria.
            Skybox fondo;
            fondo.init(src_fondo, caras);

            // 3b) P09, opcional: el RELOJ DEL DÍA (decisiones 25 a 31). El
            //     recorrido del sol se arma con la dirección del sol PINTADO que
            //     acaba de medir el fondo: pasa por él a las 16:00, y a esa hora
            //     arranca, con el reloj detenido (la tecla D lo pone en marcha).
            DiaNoche dia(fondo.direccion_sol());

            std::cout << "texturas : pasto " << tex_pasto.ancho() << "x" << tex_pasto.alto()
                      << " (" << tex_pasto.niveles() << " niveles de mipmap), tesela "
                      << kTamTesela * kMetrosPorUnidad << " m; prueba "
                      << tex_prueba.ancho() << "x" << tex_prueba.alto() << "; chapa "
                      << tex_chapa.ancho() << "x" << tex_chapa.alto()
                      << " (brillo medio " << tex_chapa.brillo_medio() << "); camuflaje "
                      << tex_camuflaje.ancho() << "x" << tex_camuflaje.alto() << std::endl;
            {
                const glm::vec3 h = fondo.color_horizonte();
                const glm::vec3 s = fondo.direccion_sol();
                std::cout << "cielo    : cubemap " << caras[0]->width << "x" << caras[0]->height
                          << " x 6; horizonte (niebla) = (" << h.r << ", " << h.g << ", "
                          << h.b << "); sol pintado en (" << s.x << ", " << s.y << ", "
                          << s.z << "), elevacion " << fondo.elevacion_sol_grados()
                          << " grados" << std::endl;
                // P09 (Parte 4): la niebla elegida y cuánto tapa el borde del
                // clipmap (la guía pide >= 92 % ahí: L/2 >= 2,5·V).
                const float borde = 0.5f * terreno.extension();   // L/2, u
                std::cout << "niebla   : exponencial, V = " << kVisibilidad * kMetrosPorUnidad
                          << " m (63 % a V, 95 % a 3V); en el borde del clipmap ("
                          << borde * kMetrosPorUnidad << " m): "
                          << std::round((1.0f - std::exp(-borde / kVisibilidad)) * 1000.0f) / 10.0f
                          << " %" << std::endl;
                // P09 (Parte 5): la corrección gamma, y qué queda en lineal.
                std::cout << "gamma    : " << kGamma << " en el shader (a_lineal / a_srgb); "
                          << "niebla en lineal = (" << std::pow(h.r, kGamma) << ", "
                          << std::pow(h.g, kGamma) << ", " << std::pow(h.b, kGamma)
                          << "); C la apaga" << std::endl;
                // P09 (opcional): el halo del sol.
                std::cout << "halo     : disco de 2 grados + resplandor en la direccion de la luz; "
                          << "bruma mas clara hacia el sol; Y cambia el modo" << std::endl;
                // P09 (opcional): el ciclo día/noche (paso 1: el sol que se
                // mueve; paso 2: la noche).
                std::cout << "dia/noche: el sol gira alrededor de un eje horizontal (sale 06:00, "
                          << "mediodia 12:00, se pone 18:00) y pasa por el pintado a las "
                          << hora_texto(dia.hora_pintado()) << "; color segun el aire que cruza, "
                          << "apagado de noche; reloj detenido (D)" << std::endl;
                const glm::vec3 piso = brillo_cielo(-90.0f);   // el mínimo de la noche
                std::cout << "noche    : cielo, niebla y ambiente al 100 % con el sol a 6 grados o mas, "
                          << "al " << std::lround((piso.r + piso.g + piso.b) / 3.0f * 100.0f)
                          << " % (azulado) desde -12 grados; de noche ilumina la luna llena, "
                          << "opuesta al sol (sale 18:00, cenit 00:00)" << std::endl;
                // P09 (día/noche, paso 3): el crepúsculo.
                const glm::vec3 hc = fondo.color_horizonte_crepusculo();
                std::cout << "crepusc. : el cielo se mezcla hacia un degrade naranja rosado (horizonte ("
                          << hc.r << ", " << hc.g << ", " << hc.b << ")) -> azul oscuro con el sol "
                          << "entre 10 y -12 grados (" << std::lround(peso_crepusculo(0.0f) * 100.0f)
                          << " % de 0 a -4 grados); la niebla, hacia su horizonte; A lo apaga" << std::endl;
                // P09 (día/noche, paso 4): las estrellas.
                std::cout << "estrellas: aparecen con el sol entre -6 grados ("
                          << std::lround(peso_estrellas(-6.0f) * 100.0f) << " %) y -12 grados ("
                          << std::lround(peso_estrellas(-12.0f) * 100.0f)
                          << " %) y giran con el sol; Z las apaga" << std::endl;
                // P09 (opcional 3): la curvatura de la Tierra. Cuánto baja el
                // horizonte a 1, 5 y 10 km de altura, calculado con el mismo
                // módulo que usan los shaders (Curvatura).
                {
                    const float R = radio_tierra(ModoCurvatura::Real);
                    std::cout << "curvatura: Tierra de " << std::lround(R * kMetrosPorUnidad / 1000.0f)
                              << " km de radio (solo visual: el FDM sigue plano); el horizonte baja";
                    for (float km : {1.0f, 5.0f, 10.0f}) {
                        const float h = km * 1000.0f / kMetrosPorUnidad;   // u
                        std::cout << (km == 1.0f ? " " : ", ")
                                  << un_decimal(horizonte_depresion_grados(h, R))
                                  << " grados a " << km << " km (horizonte a "
                                  << std::lround(horizonte_distancia(h, R) * kMetrosPorUnidad / 1000.0f)
                                  << " km)";
                    }
                    std::cout << "; F1 cambia el modo (real / sin / exagerada x50)" << std::endl;
                }
            }

            // --- Luz y niebla de la escena (Práctico 09, Partes 1 a 5) ------
            // UN SOLO LUGAR del lado de la CPU para los parámetros de la luz y
            // de la niebla: esta instancia. Desde acá se envían, en cada
            // cuadro, a los tres programas. El color del sol y el ambiente
            // son los valores por omisión de Iluminacion: 0,9 y 0,1 desde la
            // Parte 5 (decisión 18; hasta la Parte 4, 0,7 y 0,3, los de la
            // guía). Suman 1, así una cara que mira de frente al sol llega
            // justo a kd y no se "quema" en blanco.
            // Lo que cambia con TECLAS NO se carga acá: se asigna en el bucle,
            // en cada cuadro, antes de enviar `luz` (un solo lugar que lo
            // escribe; el primer cuadro ya pasa por ahí):
            //   sol_dir,     -> el reloj del día (DiaNoche; teclas D, O/P y H;
            //   sol_color       arranca en el sol PINTADO). El color es el de
            //                   mediodía (sol_mediodia, abajo) atenuado por el
            //                   aire, y apagado de noche (opcional día/noche);
            //                   desde el paso 2, de noche son los de la LUNA;
            //   ambiente,    -> el brillo del cielo según la hora (día/noche,
            //   brillo_cielo    paso 2): el ambiente es el de día
            //                   (ambiente_dia, abajo) multiplicado por él;
            //   modo_suelo   -> tecla B;
            //   niebla_color -> teclas K (cielo activo) y J (gris); en lineal
            //                   si la gamma está activa (Parte 5); por el
            //                   brillo del cielo (día/noche, paso 2);
            //   visibilidad  -> tecla N (niebla on/off);
            //   gamma        -> tecla C (corrección gamma, Parte 5);
            //   halo         -> tecla Y (halo del sol, opcional).
            // (Por eso no hay asignaciones acá: todos los campos de `luz` que
            // no son los valores por omisión dependen de alguna tecla.)
            Iluminacion luz;
            // P09 (día/noche): el color del sol al MEDIODÍA es el valor por
            // omisión de Iluminacion (0,9, decisión 18): queda definido en un
            // solo lugar. En cada cuadro, DiaNoche lo atenúa según la altura
            // del sol y el resultado va a luz.sol_color.
            const glm::vec3 sol_mediodia = luz.sol_color;
            // P09 (día/noche, paso 2): lo mismo con la luz AMBIENTE. El 0,1 de
            // Iluminacion es el de DÍA; en cada cuadro se multiplica por el
            // brillo del cielo y el resultado va a luz.ambiente.
            const glm::vec3 ambiente_dia = luz.ambiente;

            // 4) Decisión 1: la GPU ya tiene su copia -> se libera la de la CPU
            //    (el cubemap solo son ~19 MB en RGBA). Las referencias img_* y
            //    caras quedan inválidas desde acá (no se vuelven a usar).
            for (const char* clave : {"pasto", "prueba_uv", "chapa", "camuflaje"}) {
                resources.unload_image(clave);
            }
            for (int i = 0; i < 6; ++i) {
                resources.unload_image(std::string("cielo_") + kCaras[i]);
            }

            std::cout << "aeronave : " << "escena compuesta por primitivas"
                      << std::endl;
            std::cout << "FDM      : jet trainer (Roskam 'C'), trim a 5000 m / "
                      << "150 m/s; dt = " << kFdmDt << " s" << std::endl;
            std::cout << "teclas   : flechas=cabeceo/alerones, Q/E=timon, "
                      << "W/S=potencia, ESPACIO=pausa, F=wireframe, "
                      << "L=colores por nivel, "
                      << "M=geomorphing on/off, N=niebla on/off" << std::endl;
            std::cout << "teclas P08: U=imagen de prueba UV, T=apariencia del avion (original / camuflaje / chapa), "
                      << "I=mipmaps (con/sin/trampa), K=cielo cubemap/degrade, "
                      << "G=suelo continuado, 1=solo nivel fino, "
                      << "RePag/AvPag=altura sobre el terreno" << std::endl;
            std::cout << "teclas P09: B=luz del suelo (con luz/sin luz/normal constante), "
                      << "D=reloj del dia (detenido / normal: 2 min / rapido: 30 s), "
                      << "O/P=atrasar/adelantar la hora 20 min, H=hora del sol pintado, "
                      << "V=normales del avion como color, "
                      << "R=Phong / Blinn-Phong, "
                      << "J=niebla (horizonte / gris / cielo sin niebla), "
                      << "C=correccion gamma, "
                      << "Y=halo del sol (completo / solo cielo / sin halo), "
                      << "A=crepusculo (con / sin tinte), "
                      << "Z=estrellas (con / sin), "
                      << "F1=curvatura de la Tierra (real / sin / exagerada x50)" << std::endl;
            {
                GLint muestras = 0;
                glGetIntegerv(GL_SAMPLES, &muestras);
                std::cout << "MSAA     : " << muestras
                          << " muestras/pixel (antialiasing)" << std::endl;
            }

            // --- Cámara orbital (Práctico 05) + input ----------------------
            CameraSystem camara(kWindowWidth, kWindowHeight);

            // Contexto para las callbacks (cámara + toggles discretos).
            // ctx es el "tablero de interruptores" del programa: guarda el
            // estado de cada tecla de depuración (pausa, F, L, M, N, U, T, I,
            // K, G, 1, RePág/AvPág; P09: B, V, R, J, C, Y) y punteros a la
            // cámara y al reloj del día (D, O/P, H).
            // El problema que resuelve: GLFW llama a key_callback y a
            // framebuffer_size_callback con SOLO la ventana y la tecla; son
            // funciones libres y no ven las variables de main. La solución de
            // GLFW: "colgar" un puntero propio de la ventana
            // (glfwSetWindowUserPointer) y recuperarlo dentro de la callback
            // (glfwGetWindowUserPointer). El circuito:
            //   1. el usuario aprieta una tecla -> GLFW llama a key_callback;
            //   2. key_callback recupera ctx y cambia el campo (por ejemplo
            //      ctx->niebla = !ctx->niebla);
            //   3. el bucle principal lee ctx en cada cuadro y actúa (manda la
            //      niebla al shader, cambia la textura, etc.).
            // Vive en main (pila): existe mientras la ventana existe.
            AppContext ctx;
            ctx.camara = &camara;
            // P09 (día/noche): las teclas D, O/P y H cambian el reloj y la
            // hora. El sol arranca en el PINTADO del cubemap (la luz viene de
            // donde se lo ve), y H vuelve a esa hora.
            ctx.dia = &dia;
            glfwSetWindowUserPointer(window, &ctx);
            glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
            glfwSetKeyCallback(window, key_callback);

            glEnable(GL_DEPTH_TEST);
            glEnable(GL_MULTISAMPLE);   // activa el antialiasing (MSAA) pedido arriba

            // Eliminación de superficies ocultas (Práctico 07, Parte 3):
            //   - depth test (z-buffer): resuelve, por fragmento, quién está
            //     adelante (independiente del orden de dibujo).
            //   - recorte de cara trasera (back-face culling): descarta los
            //     polígonos que miran hacia el otro lado ANTES de rasterizarlos.
            //     OpenGL decide por el WINDING (sentido antihorario = cara
            //     frontal), NO usa el atributo normal. El terreno se generó
            //     antihorario visto desde arriba -> sus caras miran hacia +Z y
            //     desde arriba no se descartan.
            glEnable(GL_CULL_FACE);
            glCullFace(GL_BACK);     // descartar las traseras (default)
            glFrontFace(GL_CCW);     // antihorario = frontal (default)

            // =============================================================
            // GAME LOOP con PASO FIJO + ACUMULADOR (Práctico 06, Parte 1)
            // =============================================================
            double antes = glfwGetTime();
            double acc   = 0.0;

            while (!glfwWindowShouldClose(window)) {
                glfwPollEvents();
                processInput(window);   // ESC cierra

                // Dos relojes: el real (frame_dt) y el del modelo (kFdmDt).
                const double ahora    = glfwGetTime();
                const double frame_dt = ahora - antes;
                antes = ahora;

                // La entrada se lee UNA vez por cuadro (afuera del while
                // interno): mover la cámara/leer teclas es un control continuo
                // por cuadro, no por paso de simulación.
                input.update(window, static_cast<float>(frame_dt));

                if (!ctx.paused) {
                    // El tope de 0.25 s corta la divergencia del acumulador:
                    // si un cuadro tardó muchísimo, en vez de encadenar cada
                    // vez más pasos (y congelarse) se deja de simular en tiempo
                    // real a propósito.
                    acc += std::min(frame_dt, 0.25);
                    while (acc >= kFdmDt) {
                        // UN paso de integración (el solver hace la física de
                        // adentro) con los comandos actuales. Siempre kFdmDt,
                        // nunca frame_dt: el paso del FDM es fijo.
                        fdm.update(input.controls());
                        acc -= kFdmDt;
                    }
                    // P09 (día/noche, decisión 25): el RELOJ DEL DÍA avanza con
                    // el tiempo de la SIMULACIÓN, por eso va adentro de este if
                    // (la pausa también lo frena). Con el mismo tope de 0,25 s:
                    // un cuadro muy lento no hace saltar el sol. No necesita
                    // paso fijo (es una cuenta exacta, no una integración).
                    // Con el reloj detenido (tecla D) no se mueve.
                    dia.avanzar(static_cast<float>(std::min(frame_dt, 0.25)));
                }

                // P09 (día/noche): la HORA en el título de la ventana, como un
                // reloj de pared: se lee sin mirar la consola. Se cambia solo
                // cuando cambia el texto y no más de 10 veces por segundo (con
                // el reloj rápido los minutos cambian en todos los cuadros).
                {
                    static std::string titulo_actual;   // el que tiene la ventana ahora
                    static double ult_titulo = -1.0;    // instante del último cambio
                    const char* relojes[3] = {"reloj detenido (D)", "reloj normal: un día en 2 min",
                                              "reloj rápido: un día en 30 s"};
                    // Paso 2: de noche, "(luna)": la luz directa es la de la luna.
                    const std::string titulo =
                        std::string(kWindowTitle) + "  |  " + hora_texto(dia.hora()) + ", sol a "
                        + std::to_string(static_cast<int>(std::lround(dia.elevacion_sol()))) + "°"
                        + (dia.luz_de_luna() ? " (luna)" : "") + "  |  "
                        + relojes[static_cast<int>(dia.reloj())];
                    if (titulo != titulo_actual && ahora - ult_titulo >= 0.1) {
                        glfwSetWindowTitle(window, titulo.c_str());   // UTF-8 (por eso puede ir "°")
                        titulo_actual = titulo;
                        ult_titulo    = ahora;
                    }
                }

                // Una vez por cuadro: leer el estado ya integrado (posición NED
                // + actitud φ/θ/ψ) y llevarlo a la escena en UNIDADES (1u = 10 m).
                FlightData flight = to_world(fdm.getState());
                flight.position /= kMetrosPorUnidad;   // metros -> unidades de escena

                // Lectura de vuelo (una vez por segundo): da feedback de W/S.
                // (La velocidad NO se ve en pantalla: la cámara sigue al avión y
                // el terreno también -> no hay referencia de movimiento.)
                {
                    static double ult = -1.0;   // instante del último mensaje (para no imprimir cada cuadro)
                    if (ahora - ult >= 1.0) {
                        ult = ahora;
                        const dlfdm::AircraftState& st = fdm.getState();
                        const float tas = glm::length(st.body_velocity);
                        std::cout << "[vuelo] TAS=" << tas << " m/s ("
                                  << tas * 3.6f << " km/h)  throttle="
                                  << input.controls().throttle
                                  << "  alt=" << -st.inertial_position.z << " m"
                                  << "  sobre el terreno="
                                  << (flight.position.z - terreno.altura_terreno()) * kMetrosPorUnidad
                                  << " m" << std::endl;
                    }
                }

                // ORIGEN FLOTANTE ("floating origin"): el FDM trabaja en metros
                // y el avión está a ~5000 m (y se aleja volando), pero la cámara
                // lo sigue a pocas unidades. Con `float` (≈7 dígitos), números
                // grandes tienen un ULP grande; restar la posición de la cámara
                // (~500) a la del mundo (~500) para obtener una distancia chica
                // PIERDE PRECISIÓN y contamina la PROFUNDIDAD -> Z-FIGHTING (en
                // las uniones del avión y en el terreno). Solución: renderizar
                // RELATIVO a un punto cercano. Acá la referencia es el avión (lo
                // que la cámara mira): mismo resultado visual, coordenadas chicas
                // -> profundidad exacta. El terreno también queda relativo a él.
                const glm::vec3 pos_avion = flight.position;   // posición real (u)

                // --- Toggles de depuración -> módulos (Prácticos 07 y 08) ----
                terreno.set_colores_niveles(ctx.colores_niveles);
                terreno.set_morph(ctx.morph);
                terreno.set_solo_nivel_fino(ctx.solo_nivel_fino);
                // RePág/AvPág: el terreno se BAJA (o sube) respecto de su altitud
                // original: es como si el avión volara más alto, sin pilotear.
                terreno.set_altura_terreno(altura_terreno - ctx.altura_extra);

                // Textura del suelo según la tecla I (mipmaps) o U (prueba):
                //   I = 0: pasto con trilineal (lo correcto)
                //   I = 1: pasto SIN mipmaps (reducción GL_LINEAR): hacia el
                //          horizonte la textura titila y aparece moiré
                //   I = 2: "la trampa": niveles reservados pero NO generados
                //          (contenido indefinido; OpenGL no da ningún error)
                {
                    static int modo_aplicado = -1;   // para no re-parametrizar cada cuadro
                    if (ctx.modo_mipmap != modo_aplicado) {
                        Muestreo m;                  // trilineal + repetición
                        if (ctx.modo_mipmap == 1) {
                            m.reduccion = Filtro::Lineal;
                        }
                        tex_pasto.set_muestreo(m);
                        modo_aplicado = ctx.modo_mipmap;
                    }
                }
                const Texture* textura_suelo =
                    ctx.textura_prueba        ? &tex_prueba
                    : (ctx.modo_mipmap == 2)  ? &tex_pasto_trampa
                                              : &tex_pasto;
                terreno.set_textura(textura_suelo);

                // Avión: la imagen de prueba (U) tiene prioridad; si no, el juego
                // de materiales elegido con T (proyecto final, Parte 4). Solo el
                // camuflaje y la chapa usan una textura.
                if (ctx.textura_prueba) {
                    avion.set_apariencia(AparienciaAvion::PruebaUV, &tex_prueba);
                } else {
                    const AparienciaAvion modo =
                        kAparienciasT[static_cast<std::size_t>(ctx.apariencia_avion)].modo;
                    const Texture* textura =
                        (modo == AparienciaAvion::Camuflaje) ? &tex_camuflaje
                        : (modo == AparienciaAvion::Chapa)   ? &tex_chapa
                                                             : nullptr;
                    avion.set_apariencia(modo, textura);
                }
                fondo.set_modo(ctx.cielo_degrade ? ModoCielo::Degrade : ModoCielo::Cubemap);

                terreno.update(pos_avion);                     // ventana infinita (LOD)

                flight.position = glm::vec3(0.0f);             // avión al origen

                // El avión se ubica en la escena y la cámara lo orbita (objetivo
                // en el origen, donde quedó el avión).
                avion.update(flight);
                camara.update(glm::vec3(0.0f),
                              glm::vec3(flight.theta, flight.phi, flight.psi),
                              input.camera_cmd());

                // Práctico 08: posición del OJO. La vista lleva el mundo al
                // sistema de la cámara; su INVERSA lleva el origen de la cámara
                // (el ojo) al mundo: la 4.ª columna de inverse(vista) es el ojo.
                // Está en coordenadas RELATIVAS al avión (origen flotante); el
                // ojo en el mundo real es pos_avion + ojo_rel.
                const glm::vec3 ojo_rel = glm::vec3(glm::inverse(camara.data().view)[3]);
                const glm::vec3 ojo_mundo = pos_avion + ojo_rel;

                // Altura sobre el terreno: se informa al cambiarla (RePág/AvPág)
                // junto con la banda TEÓRICA, atan(h / (L/2)), para el clipmap
                // completo y para el nivel fino solo (la tabla de la Parte 5).
                // P09 (Parte 4): y la NIEBLA del punto más cercano del terreno.
                // La niebla usa la distancia en el ESPACIO: a una altura h el
                // suelo más cercano (el de abajo) ya está a d = h, así que
                // NINGÚN punto del terreno tiene menos niebla que
                // f = 1 - e^(-h/V). Sirve para anotar a qué altura el terreno
                // empieza a perderse (verificación de la guía).
                {
                    static float extra_informado = -1.0f;
                    if (ctx.altura_extra != extra_informado) {
                        extra_informado = ctx.altura_extra;
                        const float h = ojo_mundo.z - terreno.altura_terreno();   // u
                        const float banda_lod = glm::degrees(std::atan(h / (0.5f * terreno.extension())));
                        const float banda_fino = glm::degrees(std::atan(h / (0.5f * terreno.extension_nivel_fino())));
                        const float f_min = 1.0f - std::exp(-h / kVisibilidad);   // niebla del suelo de abajo
                        std::cout << "[altura] ojo a " << h * kMetrosPorUnidad
                                  << " m sobre el terreno -> banda teorica: clipmap "
                                  << banda_lod << " grados, solo nivel fino "
                                  << banda_fino << " grados; niebla del suelo mas cercano "
                                  << std::round(f_min * 100.0f) << " %";
                        // P09 (opcional 3): y cuánto baja el horizonte a esa
                        // altura, con el radio del modo de F1 (sin curvatura, nada).
                        if (radio_tierra(ctx.curvatura) > 0.0f) {
                            std::cout << "; el horizonte baja "
                                      << un_decimal(horizonte_depresion_grados(h, radio_tierra(ctx.curvatura)))
                                      << " grados";
                        }
                        std::cout << std::endl;
                    }
                }

                // Color de la NIEBLA = horizonte del cielo ACTIVO (cubemap o
                // degradé, tecla K). El clear usa el mismo color, aunque el
                // fondo tapa toda la pantalla.
                // P09: se actualiza en `luz`, el único lugar de estos datos.
                // P09 (Parte 4), tecla J = 1: un GRIS, para la verificación de
                // la guía: con un color que no es el del cielo, el terreno
                // lejano y el cielo dejan de coincidir y aparece una franja
                // sobre el horizonte; con el del cielo tiene que desaparecer.
                // Los dos colores están en sRGB: el horizonte es un promedio de
                // píxeles del cubemap y el gris se eligió a ojo.
                const glm::vec3 niebla_srgb =
                    (ctx.modo_niebla == 1) ? kNieblaGris : fondo.color_horizonte();
                // P09 (día/noche, paso 2): el BRILLO DEL CIELO según la altura
                // del sol (decisión 28): (1, 1, 1) de día, ~4 % azulado de
                // noche. La luz del cielo está en tres lugares y los tres se
                // oscurecen JUNTOS, con el MISMO valor:
                //   - el cielo que se ve: lo multiplica fondo.fs (uBrilloCielo);
                //   - la niebla y la luz ambiente: se multiplican acá, abajo.
                // Si la niebla no bajara con el cielo, de noche el suelo
                // lejano y el horizonte quedarían claros: una franja como la
                // de la niebla gris (J). Si bajara el cielo y no el ambiente,
                // las caras en sombra se verían como de día.
                const glm::vec3 brillo = dia.brillo_cielo();
                luz.brillo_cielo = brillo;
                luz.ambiente     = ambiente_dia * brillo;
                // P09 (día/noche, paso 3): el PESO DEL CREPÚSCULO según la
                // altura del sol (decisiones 29 y 33): 0 de día y de noche,
                // hasta 0,8 alrededor de la puesta. Con la tecla A apagada
                // (decisión 34), 0 siempre: el atardecer del paso 2. Como el
                // brillo, se usa en DOS lugares con el MISMO valor: el cielo
                // (fondo.fs, uCrepusculo) y la niebla (acá, abajo).
                const float crepusculo = ctx.crepusculo ? dia.peso_crepusculo() : 0.0f;
                luz.crepusculo = crepusculo;
                // P09 (día/noche, paso 4): LAS ESTRELLAS. Cuánto se ven según la
                // altura del sol (decisión 38: 0 con el sol a -6°, 1 desde
                // -12°; con la tecla Z apagada, 0 siempre, decisión 41) y el
                // giro al revés del cielo, para que giren con el sol (decisión
                // 30). Las dos cosas las usa solo fondo.fs: a diferencia del
                // brillo y del crepúsculo, las estrellas no cambian la niebla
                // ni la luz ambiente (su luz es muchísimo menor que la de la
                // luna), así que no se tocan acá abajo.
                luz.estrellas      = ctx.estrellas ? dia.peso_estrellas() : 0.0f;
                luz.giro_estrellas = dia.giro_estrellas();
                // P09 (opcional 3): el RADIO de la Tierra con el que se dibuja
                // (decisión 46, tecla F1: el real, 0 = plana o el exagerado).
                // Lo usan la malla del terreno y el suelo continuado: los dos
                // tienen que curvarse con la MISMA esfera (decisión 42).
                luz.radio_tierra = radio_tierra(ctx.curvatura);
                // P09 (Parte 5): CORRECCIÓN GAMMA (tecla C). Los shaders
                // mezclan la niebla en LINEAL (aplicar_niebla y el cielo de
                // fondo.fs usan uNieblaColor tal cual), así que con la
                // corrección activa el color se pasa a lineal ACÁ, una vez por
                // cuadro (en lugar de un pow por fragmento): c^2,2. Si no se
                // convirtiera, el terreno lejano llegaría a un color más claro
                // que el cielo y volvería la franja sobre el horizonte (es
                // una verificación de la guía).
                // Día/noche (paso 2): DESPUÉS de pasarlo a lineal, por el
                // brillo del cielo; la luz se multiplica en lineal, igual que
                // el cielo en fondo.fs (con la gamma apagada, los dos
                // multiplican el sRGB: también coinciden).
                // Día/noche (paso 3): ANTES del brillo, la niebla se MEZCLA
                // hacia el horizonte del degradé del crepúsculo con el mismo
                // peso con el que fondo.fs mezcla el cielo, y también en
                // lineal: el suelo lejano y el cielo del horizonte siguen
                // valiendo lo mismo (sin franja). Con la niebla gris (J) no se
                // mezcla: es la verificación de la franja y tiene que seguir
                // siendo gris.
                luz.gamma = ctx.gamma ? 1 : 0;
                // a_lineal() del código común, del lado de la CPU: c^2,2 con la
                // corrección activa; el color tal cual sin ella.
                const auto a_lineal_cpu = [&](const glm::vec3& c) {
                    return ctx.gamma ? glm::pow(c, glm::vec3(kGamma)) : c;
                };
                glm::vec3 niebla = a_lineal_cpu(niebla_srgb);
                if (ctx.modo_niebla != 1) {
                    niebla = glm::mix(niebla, a_lineal_cpu(fondo.color_horizonte_crepusculo()),
                                      crepusculo);
                }
                luz.niebla_color = niebla * brillo;
                // visibilidad = 0 es la señal de "niebla apagada" (tecla N): el
                // código común no aplica niebla si uVisibilidad <= 0 (y el
                // fondo no mezcla el cielo).
                luz.visibilidad = ctx.niebla ? kVisibilidad : 0.0f;
                // El color de BORRADO va en sRGB: glClear lo escribe DIRECTO en
                // la pantalla, sin pasar por ningún shader (y sin a_srgb). Es
                // el de la niebla ya oscurecido, vuelto a sRGB si estaba en
                // lineal (hasta el paso 2 era niebla_srgb tal cual).
                const glm::vec3 color_niebla =
                    ctx.gamma ? glm::pow(luz.niebla_color, glm::vec3(1.0f / kGamma)) : luz.niebla_color;

                // P09: el SOL. Desde el ciclo día/noche (opcional) lo da el
                // RELOJ DEL DÍA:
                //   - la dirección gira alrededor del eje horizontal según la
                //     hora (decisión 26);
                //   - el color es el de mediodía atenuado por el aire: más
                //     cálido y más débil cerca del horizonte, y apagado debajo
                //     de él, porque Phong no tiene sombras (decisión 27).
                // A las 16:00 (la hora de arranque y la de H) la luz viene del
                // sol PINTADO, como pide la Parte 2. A otras horas el pintado
                // no se mueve (es parte de la imagen) y hay dos soles.
                // (En la Parte 2 la dirección salía de sol_con_elevacion(): el
                // acimut del pintado y la elevación de O/P, entre 0° y 90°.)
                // Paso 2 (decisión 28): DE NOCHE la luz directa es la LUNA
                // llena, opuesta al sol, débil y azulada. Es la MISMA luz
                // direccional (sol_dir / sol_color): luz_directa() devuelve el
                // astro que está arriba. El cambio pasa con el sol a -1°, con
                // las dos luces en 0 (la luna se enciende recién ahí).
                const LuzDirecta astro = dia.luz_directa(sol_mediodia);
                luz.sol_dir    = astro.direccion;
                luz.sol_color  = astro.color;
                luz.modo_suelo = ctx.modo_suelo;   // B: verificación de la luz del suelo
                luz.blinn_phong = ctx.blinn_phong ? 1 : 0;   // R: modelo del brillo (P09, Parte 3)
                luz.halo        = ctx.modo_halo;             // Y: halo del sol (P09, opcional)
                //
                // Borrar la pantalla al empezar el cuadro, en dos pasos:
                //   glClearColor: solo ELIGE el color de borrado (R, G, B, A en
                //     [0, 1]). No dibuja nada; queda guardado como estado.
                //   glClear: BORRA de verdad lo que se le pide:
                //     GL_COLOR_BUFFER_BIT -> toda la imagen queda de ese color;
                //     GL_DEPTH_BUFFER_BIT -> el z-buffer vuelve a 1 (lo más
                //       lejos) en todos los píxeles. Esto es IMPRESCINDIBLE: si
                //       no, quedan las profundidades del cuadro anterior y nada
                //       se dibujaría (y el fondo con GL_LEQUAL tampoco pasaría).
                // El color de borrado casi no se ve: el fondo (Skybox) pinta
                // TODA la pantalla. Se usa el del horizonte como RED DE
                // SEGURIDAD: si el fondo no se dibujara (o algún píxel quedara
                // sin cubrir), se vería el color del cielo y no un negro.
                glClearColor(color_niebla.r, color_niebla.g, color_niebla.b, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

                // Comando discreto: alternar relleno/wireframe.
                glPolygonMode(GL_FRONT_AND_BACK,
                              ctx.wireframe ? GL_LINE : GL_FILL);

                // Uniforms de la CÁMARA (iguales para todas las piezas), por
                // programa: con glProgramUniform* cada programa tiene los suyos.
                const std::pair<const Shader*, const UniformsEscena*> programas[] = {
                    {&shader_terreno, &ue_terreno}, {&shader_aeronave, &ue_aeronave}};
                for (const auto& [sh, ue] : programas) {
                    sh->set_uniform(ue->proyeccion, camara.data().projection);
                    sh->set_uniform(ue->vista, camara.data().view);
                }
                shader_terreno.set_uniform(loc_tam_tesela, kTamTesela);

                // Práctico 09: la luz y la niebla de la ESCENA (struct `luz`) y
                // el ojo en mundo, a cada programa. El ojo es ojo_rel (relativo
                // al avión): es el MISMO sistema en el que los vertex shaders
                // dejan vPosMundo (origen flotante). Con el ojo en otro sistema
                // (ojo_mundo) la distancia de la niebla saldría mal.
                // El fondo los recibe por ParametrosFondo (más abajo).
                enviar_iluminacion(shader_terreno, ul_terreno, luz, ojo_rel);
                enviar_iluminacion(shader_aeronave, ul_aeronave, luz, ojo_rel);
                // P09 (Parte 3, tecla V): es solo del avión (la verificación
                // de las normales del terreno es la tecla B).
                shader_aeronave.set_uniform(loc_ver_normales, ctx.ver_normales ? 1 : 0);

                // LISTAS DE DIBUJO: cada módulo arma su parte como RenderItem(s)
                // (malla + modelo + material + textura). El main no sabe cuántas
                // piezas hay; solo elige CON QUÉ PROGRAMA se dibuja cada lista.
                std::vector<RenderItem> items_terreno;
                std::vector<RenderItem> items_avion;
                terreno.collect(items_terreno);   // 1 item por nivel del LOD
                avion.collect(items_avion);       // 5 items (las piezas del S-211, una por material)

                dibujar_items(shader_terreno, u_terreno, items_terreno);
                dibujar_items(shader_aeronave, u_aeronave, items_avion);

                // EL FONDO, AL ÚLTIMO (método b): solo se pinta donde la escena
                // no dibujó nada. Usa la MISMA textura de suelo que la malla, la
                // misma escala y el mismo origen de (u, v) -> sin costura.
                ParametrosFondo pf;
                pf.vista       = camara.data().view;
                pf.proyeccion  = camara.data().projection;
                pf.ojo_uv      = glm::vec2(
                    static_cast<float>(modulo_positivo(ojo_mundo.x, Terrain::kPeriodoUV)),
                    static_cast<float>(modulo_positivo(ojo_mundo.y, Terrain::kPeriodoUV)));
                pf.altura_ojo  = ojo_mundo.z - terreno.altura_terreno();
                ctx.altura_ojo = pf.altura_ojo;   // P09 (opcional 3): para el informe de F1
                pf.tam_tesela  = kTamTesela;
                pf.suelo       = textura_suelo;
                pf.suelo_continuado = ctx.suelo_continuado;
                pf.iluminacion = &luz;      // P09: la MISMA luz y niebla que la malla
                pf.ojo         = ojo_rel;   // P09: el ojo en mundo (origen flotante)
                pf.niebla_cielo = (ctx.modo_niebla != 2);   // P09, Parte 4 (J = 2: el cielo como el P08)
                fondo.draw(pf);

                glfwSwapBuffers(window);
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}

// -----------------------------------------------------------------------------
// error_callback
// -----------------------------------------------------------------------------
void error_callback(int error, const char *description){
    glfw_error_code = error;
    glfw_error_str = std::string(description);
}

// -----------------------------------------------------------------------------
// framebuffer_size_callback
// -----------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height){
    glViewport(0, 0, width, height);   // 1) el rectángulo de píxeles donde se dibuja

    // 2) Recalcular la proyección. La función es libre: recupera el contexto
    // que main dejó en el user pointer de la ventana.
    AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
    if (ctx != nullptr && ctx->camara != nullptr) {
        ctx->camara->set_viewport(width, height);
    }
}

// -----------------------------------------------------------------------------
// key_callback — comandos DISCRETOS (eventos), Práctico 06
// -----------------------------------------------------------------------------
// GLFW llama a esta función en cada evento de teclado y YA entrega el flanco:
// distingue GLFW_PRESS de GLFW_REPEAT. Por eso se filtra solo PRESS (si no, un
// toggle alternaría decenas de veces por segundo mientras se mantiene la tecla).
void key_callback(GLFWwindow* window, int key, [[maybe_unused]] int scancode,
                  int action, [[maybe_unused]] int mods){
    AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
    if (ctx == nullptr) {
        return;
    }
    // Práctico 08: RePág/AvPág aceptan también REPEAT (mantener apretada la
    // tecla sigue subiendo/bajando): no es un toggle, es un ajuste por pasos.
    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        if (key == GLFW_KEY_PAGE_UP) {
            ctx->altura_extra += kPasoAltura;                   // más alto
        }
        if (key == GLFW_KEY_PAGE_DOWN) {
            ctx->altura_extra = std::max(0.0f, ctx->altura_extra - kPasoAltura);
        }
        // Práctico 09: O/P atrasan/adelantan la HORA de a 20 min (kPasoSol =
        // 5° del recorrido), también con REPEAT (manteniendo la tecla, el sol
        // sigue moviéndose). En la Parte 2 bajaban/subían la elevación entre 0°
        // y 90°; desde el día/noche no hay topes: el sol da la vuelta entera y
        // de noche se apaga. Ojo: P ADELANTA la hora, así que a la tarde el sol
        // BAJA (y a la mañana, sube). Funcionan también con el reloj andando.
        if ((key == GLFW_KEY_O || key == GLFW_KEY_P) && ctx->dia != nullptr) {
            ctx->dia->mover((key == GLFW_KEY_P) ? kPasoSol : -kPasoSol);
            std::cout << "[O/P] " << describir_sol(*ctx->dia) << std::endl;
        }
    }
    if (action != GLFW_PRESS) {
        return;
    }
    if (key == GLFW_KEY_SPACE) {
        ctx->paused = !ctx->paused;         // pausa/reanuda la simulación
    }
    if (key == GLFW_KEY_F) {
        ctx->wireframe = !ctx->wireframe;   // alterna relleno/wireframe
    }
    if (key == GLFW_KEY_N) {
        ctx->niebla = !ctx->niebla;         // niebla on/off (P07 mejora leve; P09)
    }
    if (key == GLFW_KEY_M) {
        ctx->morph = !ctx->morph;           // geomorphing on/off (Práctico 07, LOD)
    }
    if (key == GLFW_KEY_L) {
        ctx->colores_niveles = !ctx->colores_niveles;   // un color por nivel
    }

    // --- Práctico 08: verificación de texturas y cielo -----------------------
    // Cada tecla informa por consola el estado nuevo (sirve para las capturas).
    if (key == GLFW_KEY_U) {
        ctx->textura_prueba = !ctx->textura_prueba;
        std::cout << "[U] imagen de prueba UV: " << (ctx->textura_prueba ? "SI" : "no") << std::endl;
    }
    if (key == GLFW_KEY_T) {
        // Proyecto final, Parte 4: el juego de materiales siguiente (vuelve al
        // primero después del último).
        ctx->apariencia_avion = (ctx->apariencia_avion + 1) % kCantidadAparienciasT;
        std::cout << "[T] apariencia del avion: "
                  << kAparienciasT[static_cast<std::size_t>(ctx->apariencia_avion)].nombre
                  << std::endl;
    }
    if (key == GLFW_KEY_I) {
        ctx->modo_mipmap = (ctx->modo_mipmap + 1) % 3;
        const char* modos[3] = {"CON mipmaps (trilineal)", "SIN mipmaps (GL_LINEAR)",
                                "TRAMPA: niveles reservados sin generar"};
        std::cout << "[I] filtrado del pasto: " << modos[ctx->modo_mipmap] << std::endl;
    }
    if (key == GLFW_KEY_K) {
        ctx->cielo_degrade = !ctx->cielo_degrade;
        std::cout << "[K] cielo: " << (ctx->cielo_degrade ? "degrade 1D" : "cubemap") << std::endl;
    }
    if (key == GLFW_KEY_G) {
        ctx->suelo_continuado = !ctx->suelo_continuado;
        std::cout << "[G] suelo continuado: " << (ctx->suelo_continuado ? "SI" : "no (se ve la banda)") << std::endl;
    }
    if (key == GLFW_KEY_1) {
        ctx->solo_nivel_fino = !ctx->solo_nivel_fino;
        std::cout << "[1] terreno: " << (ctx->solo_nivel_fino ? "SOLO el nivel fino (como el P07)"
                                                              : "clipmap completo") << std::endl;
    }

    // --- Práctico 09 (Parte 2): verificación de la luz del suelo ---------------
    if (key == GLFW_KEY_B) {
        // Los tres modos de la verificación de la guía, desde la misma cámara
        // (con ESPACIO se pausa el vuelo para que la cámara no se mueva).
        ctx->modo_suelo = (ctx->modo_suelo + 1) % 3;
        const char* modos[3] = {"CON luz (normales del terreno)",
                                "SIN luz (el color es kd, como el P08)",
                                "con luz y NORMAL CONSTANTE (0, 0, 1): el relieve desaparece"};
        std::cout << "[B] suelo: " << modos[ctx->modo_suelo] << std::endl;
    }
    // H: la hora del sol PINTADO (16:00): la luz vuelve a venir de donde se lo
    // ve en el cubemap (lo que pide la Parte 2). No cambia la velocidad del
    // reloj: si está andando, sigue desde ahí.
    if (key == GLFW_KEY_H && ctx->dia != nullptr) {
        ctx->dia->volver_al_pintado();
        std::cout << "[H] la hora del sol pintado: " << describir_sol(*ctx->dia) << std::endl;
    }

    // --- Práctico 09, opcional: el reloj del CICLO DÍA/NOCHE (decisión 25) ---
    // D recorre las velocidades: detenido -> normal (un día en 2 min) ->
    // rápido (un día en 30 s) -> detenido. La pausa (Espacio) también lo frena,
    // porque avanza con el tiempo de la simulación.
    if (key == GLFW_KEY_D && ctx->dia != nullptr) {
        const DiaNoche::Reloj r = ctx->dia->cambiar_reloj();
        const char* nombres[3] = {"DETENIDO", "NORMAL (un dia en 2 min)", "RAPIDO (un dia en 30 s)"};
        std::cout << "[D] reloj: " << nombres[static_cast<int>(r)] << "; "
                  << describir_sol(*ctx->dia) << (ctx->paused ? " (con la PAUSA puesta no avanza)" : "")
                  << std::endl;
    }

    // --- Práctico 09 (Parte 3): verificación de la luz del avión --------------
    if (key == GLFW_KEY_V) {
        // Lo primero que pide la guía: ver las normales ANTES de mirar la luz.
        ctx->ver_normales = !ctx->ver_normales;
        std::cout << "[V] avion: " << (ctx->ver_normales
                     ? "NORMALES como color (+X rosado, +Y verde claro, +Z lila)"
                     : "con luz") << std::endl;
    }
    if (key == GLFW_KEY_R) {
        ctx->blinn_phong = !ctx->blinn_phong;
        std::cout << "[R] brillo especular: " << (ctx->blinn_phong
                     ? "Blinn-Phong (N.H, exponente ns x 4)"
                     : "Phong (R.V)") << std::endl;
    }

    // --- Práctico 09 (Parte 4): verificación de la niebla ---------------------
    if (key == GLFW_KEY_J) {
        // 0: lo correcto. 1: la verificación de la guía (niebla gris: aparece la
        // franja sobre el horizonte). 2: el cielo sin la mezcla del horizonte,
        // como en el P08 (vuelve la línea recta entre el suelo y el cielo).
        ctx->modo_niebla = (ctx->modo_niebla + 1) % 3;
        const char* modos[3] = {"color del HORIZONTE del cielo, cielo con niebla (correcto)",
                                "GRIS (aparece una franja sobre el horizonte)",
                                "cielo SIN niebla, como el P08 (vuelve la linea del horizonte)"};
        std::cout << "[J] niebla: " << modos[ctx->modo_niebla] << std::endl;
    }

    // --- Práctico 09 (Parte 5): verificación de la corrección gamma ----------
    if (key == GLFW_KEY_C) {
        // La guía pide poder compararla durante la ejecución. Con la corrección:
        // el CIELO tiene que verse IGUAL, la sombra llega más GRADUAL y la cara
        // en sombra queda más clara; la diferencia se nota más en el avión (con
        // brillo) que en el terreno (la textura la disimula).
        ctx->gamma = !ctx->gamma;
        std::cout << "[C] correccion gamma: " << (ctx->gamma
                     ? "ACTIVA (cuentas en lineal, salida en sRGB)"
                     : "APAGADA (cuentas sobre valores sRGB, como hasta la Parte 4)")
                  << std::endl;
    }

    // --- Práctico 09 (opcional): el halo del sol -------------------------------
    if (key == GLFW_KEY_Y) {
        // 0: lo completo. 1: sin el brillo de la bruma (se ve qué aporta: con el
        // sol bajo, el horizonte no brilla y el disco se hunde en la bruma). 2: sin halo, como la
        // Parte 5. El halo del cielo se ve sobre el degradé (K) o con la luz
        // movida (O/P); sobre el sol pintado casi no se nota (ya es blanco).
        ctx->modo_halo = (ctx->modo_halo + 1) % 3;
        const char* modos[3] = {"COMPLETO (halo en el cielo + bruma mas clara hacia el sol)",
                                "solo el halo del CIELO (la niebla, de un solo color)",
                                "SIN halo (como la Parte 5)"};
        std::cout << "[Y] halo del sol: " << modos[ctx->modo_halo] << std::endl;
    }

    // --- Práctico 09 (opcional día/noche, paso 3): el crepúsculo ---------------
    // Decisión 34: A (de "atardecer") prende y apaga el tinte del crepúsculo,
    // para mostrar qué agrega. Apagado, el atardecer es el del paso 2: el cielo
    // solo se oscurece. Se ve mejor alrededor de las 18:00 (O/P), mirando al
    // horizonte. Afecta al cielo y a la niebla juntos (los dos usan el mismo
    // peso), así que con o sin tinte no aparece franja.
    if (key == GLFW_KEY_A) {
        ctx->crepusculo = !ctx->crepusculo;
        std::cout << "[A] crepusculo: " << (ctx->crepusculo
                     ? "CON tinte (el cielo y la niebla se mezclan hacia el naranja rosado)"
                     : "SIN tinte (como el paso 2: el cielo solo se oscurece)");
        if (ctx->dia != nullptr) {
            std::cout << "; " << describir_sol(*ctx->dia);
        }
        std::cout << std::endl;
    }

    // --- Práctico 09 (opcional día/noche, paso 4): las estrellas ----------------
    // Decisión 41: Z prende y apaga las estrellas, para mostrar qué agregan
    // (como A con el crepúsculo). Se ven de noche: con O/P, a las 18:40 (el
    // sol a -10°) ya están al 78 %, y a las 19:00, enteras. No cambia nada
    // más: ni la niebla ni la luz.
    if (key == GLFW_KEY_Z) {
        ctx->estrellas = !ctx->estrellas;
        std::cout << "[Z] estrellas: " << (ctx->estrellas
                     ? "CON estrellas (de noche)"
                     : "SIN estrellas (como el paso 3)");
        if (ctx->dia != nullptr) {
            std::cout << "; " << describir_sol(*ctx->dia);
        }
        std::cout << std::endl;
    }

    // --- Práctico 09 (opcional 3): la curvatura de la Tierra --------------------
    // Decisión 46: F1 recorre real -> sin curvatura -> exagerada -> real.
    //   - real: la Tierra de verdad (6371 km). A 5 km el horizonte baja 2,3°;
    //   - sin: la Tierra plana de antes, para comparar;
    //   - exagerada: 50 veces más chica (127 km). A 5 km el horizonte baja 16°:
    //     sirve para VERIFICAR que la malla y el suelo continuado se curvan
    //     igual (con el radio real, la diferencia sería invisible).
    // La consola dice cuánto baja el horizonte a la altura del ojo de ahora.
    if (key == GLFW_KEY_F1) {
        switch (ctx->curvatura) {
            case ModoCurvatura::Real:      ctx->curvatura = ModoCurvatura::Sin;       break;
            case ModoCurvatura::Sin:       ctx->curvatura = ModoCurvatura::Exagerada; break;
            case ModoCurvatura::Exagerada: ctx->curvatura = ModoCurvatura::Real;      break;
        }
        std::cout << "[F1] curvatura: " << describir_curvatura(ctx->curvatura, ctx->altura_ojo)
                  << std::endl;
    }
}

// -----------------------------------------------------------------------------
// processInput — ESC para cerrar
// -----------------------------------------------------------------------------
void processInput(GLFWwindow *window){
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS){
        glfwSetWindowShouldClose(window, true);
    }
}

// -----------------------------------------------------------------------------
// print_gl_version
// -----------------------------------------------------------------------------
void print_gl_version(void){
    std::cout << " OpenGL Vendor: "
              << glGetString(GL_VENDOR) << std::endl;
    std::cout << " OpenGL Renderer: "
              << glGetString(GL_RENDERER) << std::endl;
    std::cout << " OpenGL Version: "
              << glGetString(GL_VERSION) << std::endl;
    std::cout << " GLSL Version: "
              << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
}
