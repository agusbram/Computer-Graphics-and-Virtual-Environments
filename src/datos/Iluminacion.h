// -----------------------------------------------------------------------------
// Iluminacion.h — parámetros de la LUZ y de la NIEBLA de la escena (Práctico 09)
//
// Es la cara CPU de assets/shaders/iluminacion.glsl: los mismos datos, del lado
// de C++. La guía (Parte 1) pide que estos parámetros:
//   - se definan en UN ÚNICO LUGAR del lado de la CPU: una sola instancia de
//     Iluminacion, que vive en main;
//   - se envíen desde ahí a TODOS los programas que los usan: terreno,
//     aeronave y fondo. Si alguno usara otros valores, la diferencia se vería
//     como una costura (por ejemplo, entre la malla y el suelo continuado).
//
// Decisiones (Práctico 09, pregunta 3):
//   1. UN STRUCT PROPIO, de solo datos (como FlightData o CameraData). No
//      pertenece a ningún módulo de dibujo: el terreno, el avión y el fondo lo
//      LEEN, ninguno es su dueño.
//   2. SE ENVÍA EN CADA CUADRO. La posición del ojo (uOjo) cambia en todos los
//      cuadros de todos modos; el sol y la niebla cambian con teclas. Son unos
//      pocos uniforms por programa: no vale la pena llevar la cuenta de "qué
//      cambió".
//   3. LAS UBICACIONES SE BUSCAN UNA VEZ por programa (UniformsIluminacion),
//      igual que UniformsEscena/UniformsPieza en main. Con glProgramUniform*
//      cada programa tiene SUS PROPIOS uniforms aunque se llamen igual, así
//      que hay un UniformsIluminacion por programa.
//   4. BÚSQUEDA SIN AVISO: un programa puede no usar alguno de estos uniforms
//      (el compilador de GLSL elimina los que no se usan y su ubicación es -1).
//      Por ejemplo, en la Parte 1 nadie llamaba todavía a iluminar() y los del
//      sol no existían en ningún programa; desde la Parte 2 el suelo (ks = 0)
//      no usa uOjo ni uBlinnPhong, porque el compilador elimina la especular
//      que multiplica a cero. glProgramUniform* con -1 no hace nada.
//      Para no perder de vista un nombre mal escrito, al buscarlos se informa
//      por consola cuántos usa cada programa y cuáles no.
//
// Coordenadas: "MUNDO" en este proyecto es el sistema con ORIGEN FLOTANTE (el
// avión en el origen, ver main.cpp). La dirección del sol no cambia con eso
// (una dirección no depende del origen); la posición del ojo (uOjo) tiene que
// estar en ESE mismo sistema: el ojo relativo al avión (ojo_rel en main).
// -----------------------------------------------------------------------------

#pragma once

#include <string>          // std::string: el nombre del programa en el informe de consola

#include <glm/glm.hpp>     // glm::vec3: direcciones y colores; glm::mat3: el giro de las estrellas

#include "infraestructura/Shader.h"  // Shader: el programa al que se le buscan y envían los uniforms

// Los parámetros de la escena. Los valores por omisión son los de la guía; main
// los ajusta (el sol pintado y el horizonte del cubemap los calcula el Skybox).
struct Iluminacion {
    // --- Sol (luz direccional, Parte 2) ---
    // Luz DIRECCIONAL: el sol está tan lejos que sus rayos llegan PARALELOS a
    // toda la escena. Por eso es una sola dirección para todos los puntos (la
    // w = 0 de las filminas) y no una posición: no se calcula L por fragmento.
    glm::vec3 sol_dir {0.0f, 0.0f, 1.0f};   // dirección HACIA el sol (de la superficie a la luz), mundo, unitaria
    // Valores (decisión 18, Parte 5): sol 0,9 y ambiente 0,1, elegidos con la
    // corrección gamma ACTIVA. Hasta la Parte 4 eran 0,7 y 0,3 (los de la
    // guía); con la gamma, 0,3 de ambiente deja la cara en sombra al 58 % del
    // color de la textura (0,3^(1/2,2)) y el relieve se aplana. Con 0,1 queda
    // al 35 % (0,1^(1/2,2)), casi como el 30 % que se veía sin corrección.
    // Son PROPORCIONES de luz (lineales): no se convierten con a_lineal.
    // Desde el ciclo día/noche (opcional), main reemplaza sol_dir y sol_color
    // en cada cuadro con lo que calcula el reloj del día (DiaNoche): el 0,9 de
    // acá queda como el color del sol al MEDIODÍA, y el aire lo atenúa cuando
    // el sol baja. Desde el paso 2, DE NOCHE estos dos campos llevan la LUNA
    // (DiaNoche::luz_directa): la escena tiene UNA luz direccional, que es la
    // del astro que está arriba. Los nombres quedan "sol" (y los uniforms
    // uSolDir y uSolColor) porque de día, que es casi todo el tiempo, lo es.
    // Lo mismo con el ambiente: el 0,1 es el de DÍA y main lo multiplica en
    // cada cuadro por brillo_cielo (más abajo).
    glm::vec3 sol_color {0.9f};             // color e intensidad del sol (lineal: proporción de la luz)
    glm::vec3 ambiente {0.1f};              // luz ambiente (0,1 + 0,9 = 1: sin zonas quemadas)

    // --- Brillo del cielo (opcional día/noche, paso 2; decisión 28) ---
    // Cuánto queda de la luz del CIELO de día, por canal: (1, 1, 1) con el sol
    // alto y ~4 % azulado de noche (DiaNoche::brillo_cielo). La luz del cielo
    // aparece en tres lugares, y los tres tienen que oscurecerse JUNTOS:
    //   - el CIELO que se ve (el cubemap o el degradé): fondo.fs lo multiplica
    //     por este valor (uniform uBrilloCielo). Es el único que necesita
    //     viajar a un shader;
    //   - el color de la NIEBLA (es luz del cielo dispersada por el aire) y
    //   - la luz AMBIENTE (la que llega del cielo a las caras en sombra):
    //     a estos dos los multiplica main en la CPU, una vez por cuadro, y ya
    //     llegan oscurecidos a los shaders en niebla_color y ambiente.
    // Si el cielo se oscureciera y la niebla no, el horizonte quedaría con una
    // franja clara (la verificación de la Parte 4, con la niebla gris).
    glm::vec3 brillo_cielo {1.0f};

    // --- Crepúsculo (opcional día/noche, paso 3; decisiones 29, 32 a 34) ---
    // Cuánto se MEZCLA el cielo hacia el degradé del crepúsculo (naranja
    // rosado en el horizonte, azul oscuro arriba; lo arma el Skybox): 0 de día
    // y de noche, hasta 0,8 alrededor de la puesta (DiaNoche::peso_crepusculo;
    // tecla A: 0 siempre, para comparar). Como el brillo del cielo, aparece en
    // DOS lugares que tienen que cambiar JUNTOS, con el MISMO valor:
    //   - el CIELO que se ve: fondo.fs lo mezcla (uniform uCrepusculo);
    //   - el color de la NIEBLA: main lo mezcla en la CPU hacia el horizonte
    //     del crepúsculo (Skybox::color_horizonte_crepusculo), y ya llega
    //     mezclado en niebla_color.
    // Si el cielo se tiñera y la niebla no, en el horizonte quedaría una franja
    // (el cielo naranja arriba, el suelo lejano gris azulado abajo).
    float     crepusculo {0.0f};

    // --- Estrellas (opcional día/noche, paso 4; decisiones 30 y 35 a 41) ---
    // Cuánto se ven las estrellas: 0 con el sol a -6° o más arriba, 1 desde
    // -12° (DiaNoche::peso_estrellas, decisión 38; tecla Z: 0 siempre, para
    // comparar). A diferencia del brillo y del crepúsculo, las estrellas están
    // en UN solo lugar, el cielo (fondo.fs, uniform uEstrellas): no son luz que
    // ilumine el suelo ni cambian el color de la niebla (su luz, sumada, es
    // muchísimo menor que la de la luna).
    float     estrellas {0.0f};
    // El GIRO AL REVÉS del cielo (DiaNoche::giro_estrellas): lleva la dirección
    // de un píxel del cielo, en mundo, a la dirección en el "mapa de estrellas"
    // fijo. Así las estrellas giran con el sol (decisión 30). Identidad = el
    // cielo de las 6:00. Uniform uGiroEstrellas, solo en fondo.fs.
    glm::mat3 giro_estrellas {1.0f};

    // --- Curvatura de la Tierra (opcional 3; decisiones 42 a 47) ---
    // El RADIO de la Tierra con el que se DIBUJA, en unidades de escena:
    // 637 100 u (6371 km) en el modo real, 0 = sin curvatura (la Tierra plana
    // de antes) o 12 742 u en el modo exagerado (tecla F1; radio_tierra() de
    // Curvatura.h). No es luz ni niebla, pero va acá por lo mismo que el halo
    // o la gamma: lo usan DOS programas que tienen que coincidir, la malla del
    // terreno (terreno.vs baja e inclina cada vértice) y el suelo continuado
    // (fondo.fs: el rayo choca con la esfera). Si usaran radios distintos, en
    // el borde de la malla quedaría un escalón. Uniform uRadioTierra.
    float     radio_tierra {0.0f};

    // --- Niebla ---
    // Parte 4: EXPONENCIAL, f = 1 - e^(-d/V) (aplicar_niebla, código común). Un
    // solo parámetro, la VISIBILIDAD V. (Hasta la Parte 3 era la lineal del
    // Práctico 08, con un inicio y un fin.) main elige V (kVisibilidad) y
    // la pone en 0 con la tecla N.
    glm::vec3 niebla_color {0.5f};          // color del horizonte del cielo (lo calcula el Skybox; J: gris).
                                            // P09, Parte 5: en LINEAL si gamma = 1 (main lo convierte)
    float     visibilidad {1000.0f};        // V, u de escena (1000 u = 10 km; Parte 4: 6 km): a V, 63 %;
                                            // <= 0 -> sin niebla (tecla N)

    // --- Verificación de la luz del suelo (Parte 2, tecla B) ---
    // 0 = con luz y las normales del terreno; 1 = sin luz (color = kd, como el
    // P08); 2 = con luz y la normal constante (0, 0, 1). Va acá y no en un
    // uniform propio del terreno porque lo usan DOS programas (la malla del
    // terreno y el suelo continuado del fondo) y los dos tienen que cambiar
    // juntos; así viaja por el mismo camino que el sol y la niebla.
    int       modo_suelo {0};

    // --- Modelo del brillo especular (Parte 3, tecla R) ---
    // 0 = Phong (vector reflejado R), 1 = Blinn-Phong (vector medio H, con el
    // exponente x 4). Es de la ESCENA y no del avión: el modelo es UNO para
    // toda la escena (en el suelo no se nota porque su ks = 0).
    int       blinn_phong {0};

    // --- Corrección gamma (Parte 5, tecla C) ---
    // 1 = activa (lo correcto): los shaders pasan los colores a lineal, hacen
    // las cuentas y escriben el resultado en sRGB (a_lineal / a_srgb del
    // código común). 0 = sin corrección, como hasta la Parte 4. Es de la
    // ESCENA: los tres programas tienen que convertir (o no) a la vez; si uno
    // solo lo hiciera, el borde entre la malla y el suelo continuado se vería.
    // Ojo: con gamma = 1, `niebla_color` también tiene que estar en lineal.
    int       gamma {1};

    // --- Halo del sol (opcional, tecla Y; decisiones 20 a 24) ---
    // 0 = completo: el halo en el cielo (disco + resplandor, fondo.fs) y la
    //     bruma que se aclara hacia el sol (color_niebla, código común);
    // 1 = solo el halo del cielo (la niebla vuelve a ser de un solo color);
    // 2 = sin halo, como la Parte 5.
    // Es de la ESCENA y no del fondo: la bruma la usan los TRES programas (la
    // niebla del terreno, del avión y del suelo continuado), y el suelo lejano
    // y el cielo del horizonte tienen que cambiar juntos (si no, costura).
    int       halo {0};
};

// Ubicaciones de los uniforms de iluminacion.glsl en UN programa. -1 = el
// programa no lo usa (o todavía no se buscó).
struct UniformsIluminacion {
    int sol_dir = -1, sol_color = -1, ambiente = -1, ojo = -1;
    int niebla_color = -1, visibilidad = -1;   // P09, Parte 4: uVisibilidad reemplaza a inicio/fin
    int modo_suelo = -1;   // P09, Parte 2 (tecla B)
    int blinn_phong = -1;  // P09, Parte 3 (tecla R)
    int gamma = -1;        // P09, Parte 5 (tecla C)
    int halo = -1;         // P09, opcional "halo del sol" (tecla Y)
    int brillo_cielo = -1; // P09, opcional día/noche, paso 2 (solo lo usa el fondo)
    int crepusculo = -1;   // P09, opcional día/noche, paso 3 (solo lo usa el fondo)
    int estrellas = -1;    // P09, opcional día/noche, paso 4 (solo lo usa el fondo)
    int giro_estrellas = -1;   // ídem
    int radio_tierra = -1; // P09, opcional 3 (curvatura): el fondo y la malla del terreno
};

// Busca (una vez) las ubicaciones en el programa e informa por consola cuántas
// usa: "[luz] fondo: usa 8 de 10 (no usa: uOjo, ...)". `nombre` es solo para
// ese informe.
UniformsIluminacion buscar_uniforms_iluminacion(const Shader& programa,
                                                const std::string& nombre);

// Envía los parámetros de la escena y la posición del ojo (mundo, origen
// flotante) al programa. Se llama en cada cuadro, una vez por programa.
void enviar_iluminacion(const Shader& programa, const UniformsIluminacion& u,
                        const Iluminacion& luz, const glm::vec3& ojo);

// (Hasta el halo del sol acá estaba sol_con_elevacion(), de las teclas O/P de
// la Parte 2: la dirección con el acimut del sol pintado y otra elevación,
// entre 0° y 90°. Desde el ciclo día/noche, la dirección y el color del sol los
// calcula el reloj del día: ver DiaNoche.h.)
