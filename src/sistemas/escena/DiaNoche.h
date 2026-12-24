// -----------------------------------------------------------------------------
// DiaNoche.h — el CICLO DÍA/NOCHE (Práctico 09, opcional 2)
//
// Lo que pide la guía: "la dirección del sol puede variar con el tiempo de la
// simulación: girando alrededor de un eje horizontal, el sol sale, sube hasta
// el mediodía, baja y se pone". Y para que sea creíble:
//   - el color del sol se vuelve más cálido (anaranjado) cerca del horizonte;
//   - debajo del horizonte hay que APAGARLO: Phong no tiene sombras, así que
//     la panza del avión quedaría iluminada a través del terreno;
//   - la luz ambiente y el cielo se oscurecen (paso 2).
//
// Este módulo es el RELOJ del ciclo y las cuentas que salen de la hora. Se
// hace en 4 pasos (ver Practico09-Decisiones.md):
//   1. el sol que se mueve: reloj, recorrido, color y apagado    ✔
//   2. la noche: cielo, niebla y ambiente más oscuros, y la luna ✔
//   3. el tinte del cielo en el crepúsculo                       ✔
//   4. las estrellas                                             ✔ <- el último agregado
//
// LA HORA ES UN ÁNGULO: cuánto giró el sol desde que salió.
//     0° = sale (6:00)            90° = mediodía (12:00)
//   180° = se pone (18:00)       270° = medianoche (0:00)
// Un giro completo son 24 h: 15° por hora, y 5° son 20 minutos.
//
// Decisiones (25 a 31; acá, las del paso 1):
//   25. RELOJ con tres velocidades (tecla D): detenido -> normal (un día en
//       2 min) -> rápido (un día en 30 s). Avanza con el tiempo de la
//       SIMULACIÓN: la pausa (Espacio) también lo frena. O/P mueven la hora de
//       a 20 min y H vuelve a la hora del sol pintado. Arranca DETENIDO en esa
//       hora: al abrir el programa, la luz viene de donde se ve el sol.
//   26. RECORRIDO: un eje HORIZONTAL (lo que dice la guía), orientado para que
//       el sol pase por el sol PINTADO del cubemap. Sale del lado opuesto al
//       pintado, pasa por el cenit al mediodía y se pone del lado del pintado,
//       que queda como "el sol de las 16:00" (29,8°): a esa hora el halo
//       coincide con él. Con el eje horizontal, al mediodía el sol pasa por el
//       cenit, como en el ecuador en un equinoccio.
//   27. COLOR: la luz se atenúa al cruzar el aire con la MISMA ley que la
//       niebla de la Parte 4, e^(-τ·camino), pero el aire dispersa más el azul
//       que el rojo (un τ por canal). Con el sol bajo, el camino por el aire
//       es mucho más largo y queda sobre todo el rojo. Ver masa_de_aire() y
//       transmitancia_aire().
//   31. UN MÓDULO PROPIO, sin dependencias: ni OpenGL ni otros módulos, solo
//       glm. Es un "sistema" como los de Arquitectura-Proyecto.md: main lo
//       avanza en cada cuadro y copia lo que sale (la dirección y el color del
//       sol) a la luz de la escena (struct Iluminacion). Las cuentas se pueden
//       probar sin abrir una ventana: tests/main_test_dia_noche.cpp.
//
// La del paso 2:
//   28. LA NOCHE. Dos cosas, las dos según la elevación del sol:
//       - el BRILLO DEL CIELO (brillo_cielo): cuánto queda de la luz del cielo
//         de día. 1 con el sol a 6° o más; baja en el crepúsculo; desde -12°
//         (noche cerrada) queda en un mínimo de ~4 %, azulado. main multiplica
//         por él al cielo (fondo.fs), a la niebla y a la luz ambiente: los tres
//         son luz del cielo.
//       - la LUNA LLENA, del lado opuesto al sol: de noche ES la luz directa
//         (la misma luz direccional que de día es el sol), débil (~8 % del sol
//         de mediodía) y azulada. Una luna llena está siempre opuesta al sol:
//         cuando el sol está arriba ella está abajo, y al revés. Por eso alcanza
//         con UNA luz: la que esté arriba (luz_directa). El halo del cielo
//         (fondo.fs), que dibuja un disco en la dirección de esa luz, dibuja la
//         luna sin cambios.
//
// Las del paso 3 (el CREPÚSCULO):
//   29. Un DEGRADÉ DEL CREPÚSCULO (naranja rosado en el horizonte, azul oscuro
//       arriba; lo arma el Skybox, como el degradé del P08) y el cielo se
//       MEZCLA hacia él con el sol cerca del horizonte. La niebla toma el
//       horizonte de esa mezcla: no queda franja.
//   32. El tinte rodea TODO el horizonte por igual (no depende de hacia dónde
//       se mire). El lado del sol ya sale más naranja por la bruma del halo.
//   33. La mezcla llega como mucho al 80 %: las nubes del cubemap se siguen
//       viendo, teñidas.
//   (34, la tecla A que lo apaga para comparar, está en main.)
//   Este módulo da solo CUÁNTO se mezcla según la hora: peso_crepusculo().
//   Los colores son del cielo (Skybox) y la mezcla la hacen fondo.fs (el
//   cielo) y main (la niebla).
//
// Las del paso 4 (las ESTRELLAS; la 30 dice cómo: procedurales en fondo.fs,
// que aparecen al oscurecer y giran con el sol):
//   38. APARECEN entre el sol a -6° (fin del crepúsculo civil: se ven las
//       primeras) y -12° (noche cerrada: todas). Ver peso_estrellas(). Así
//       arrancan cuando el naranja del crepúsculo ya se está yendo.
//   GIRAN CON EL SOL (decisión 30): están pegadas a una esfera que gira con
//   la MISMA rotacion() que el sol. Para dibujarlas, fondo.fs tiene que
//   "deshacer" ese giro: ver giro_estrellas().
//   (35 a 37 y 39, cómo se reparten, su brillo, su color y las nubes, son del
//   shader, fondo.fs; 40, sin titileo; 41, la tecla Z, está en main.)
// -----------------------------------------------------------------------------

#pragma once

#include <string>        // std::string: la hora como texto ("16:00")

#include <glm/glm.hpp>   // glm::vec3, mat3: direcciones, colores y el giro del sol

// Paso 2 (decisión 28): la LUZ DIRECTA de la escena en un momento del día: el
// sol o la luna. Es lo que main copia en Iluminacion::sol_dir y sol_color (los
// uniforms uSolDir y uSolColor siguen llamándose "sol": de noche llevan la luna).
struct LuzDirecta {
    glm::vec3 direccion {0.0f, 0.0f, 1.0f};   // HACIA el astro: mundo, Z arriba, unitaria
    glm::vec3 color {0.0f};                   // lineal (proporción de luz); (0, 0, 0) = no ilumina
    bool      es_luna {false};                // true: es la luz de la luna (de noche)
};

class DiaNoche {
public:
    // Velocidades del reloj, en el orden en que las recorre la tecla D.
    enum class Reloj { Detenido, Normal, Rapido };

    // Arma el recorrido con la dirección HACIA el sol pintado del cubemap
    // (mundo, Z arriba, unitaria, por encima del horizonte; la mide el Skybox).
    // La hora arranca en la del sol pintado y el reloj, detenido.
    explicit DiaNoche(const glm::vec3& dir_sol_pintado);

    // --- El reloj -----------------------------------------------------------
    // Avanza la hora según la velocidad del reloj. dt = segundos de simulación
    // de este cuadro (main no lo llama con la pausa puesta). Detenido: nada.
    void  avanzar(float dt);
    // Tecla D: pasa a la velocidad siguiente y la devuelve.
    Reloj cambiar_reloj();
    // Teclas O/P: suma `grados` a la hora (negativo = atrasar). Da la vuelta:
    // la hora queda siempre en [0°, 360°).
    void  mover(float grados);
    // Tecla H: vuelve a la hora del sol pintado. No cambia la velocidad.
    void  volver_al_pintado();

    // --- Lo que sale de la hora -----------------------------------------------
    Reloj     reloj() const { return reloj_; }
    float     angulo() const { return angulo_; }   // la hora como ángulo, [0°, 360°)
    float     hora() const;                        // la hora en un reloj de 24 h, [0, 24)
    float     hora_pintado() const;                // la hora a la que el sol pasa por el pintado
    glm::vec3 eje() const { return eje_; }         // el eje de giro: horizontal, unitario
    // El GIRO del sol desde la salida: angulo_ grados alrededor de eje_. (El
    // paso 4 lo usa también para que las estrellas giren con el sol: ver
    // giro_estrellas().)
    glm::mat3 rotacion() const;
    // Paso 4: el giro AL REVÉS (la inversa de rotacion()). Lleva una dirección
    // del MUNDO (hacia dónde mira un píxel del cielo) a la dirección en el
    // "mapa de estrellas" fijo, que es el cielo de las 6:00. Ver el .cpp.
    glm::mat3 giro_estrellas() const;
    glm::vec3 direccion_sol() const;               // HACIA el sol: mundo, Z arriba, unitaria
    float     elevacion_sol() const;               // grados sobre el horizonte (negativa de noche)
    // El color del sol que llega al suelo: el de MEDIODÍA (`color_mediodia`;
    // 0,9 por la decisión 18) atenuado por el aire y, debajo del horizonte,
    // apagado. Es LINEAL (una proporción de luz), como Iluminacion::sol_color.
    glm::vec3 color_sol(const glm::vec3& color_mediodia) const;

    // --- La noche (paso 2, decisión 28) ---------------------------------------
    // La LUNA LLENA: del lado opuesto al sol. A medianoche, en el cenit.
    glm::vec3 direccion_luna() const;              // HACIA la luna: -direccion_sol()
    float     elevacion_luna() const;              // grados: -elevacion_sol()
    // El color de la luz de la luna que llega al suelo: una fracción azulada
    // (~8 %) del sol de mediodía, atenuada por el aire igual que el sol (sale
    // rojiza). Se enciende recién cuando el sol terminó de apagarse: es 0
    // mientras el sol está a -1° o más arriba (ver encendido_luna).
    glm::vec3 color_luna(const glm::vec3& color_mediodia) const;
    // true cuando la luz directa es la de la luna: el sol a -1° o más abajo
    // (su disco ya se hundió entero y su luz es 0).
    bool      luz_de_luna() const;
    // LA luz directa de la escena: el sol mientras está encendido; la luna
    // después. En el cambio (sol a -1°) las dos valen 0: la dirección salta al
    // lado opuesto sin que se note (no ilumina nada).
    LuzDirecta luz_directa(const glm::vec3& color_mediodia) const;
    // Cuánto queda de la luz del CIELO de día, por canal: (1, 1, 1) con el sol
    // alto, ~4 % azulado de noche. main multiplica por esto al cielo, a la
    // niebla y a la luz ambiente. Ver la función libre brillo_cielo().
    glm::vec3 brillo_cielo() const;

    // --- El crepúsculo (paso 3, decisiones 29 y 33) ----------------------------
    // Cuánto se mezcla el cielo (y la niebla) hacia el degradé del crepúsculo,
    // en [0; 0,8]: 0 de día y de noche, 0,8 entre la puesta y el sol a -4°.
    // Ver la función libre peso_crepusculo().
    float     peso_crepusculo() const;

    // --- Las estrellas (paso 4, decisión 38) ------------------------------------
    // Cuánto se ven, en [0; 1]: 0 con el sol a -6° o más arriba, 1 desde -12°.
    // Ver la función libre peso_estrellas().
    float     peso_estrellas() const;

private:
    glm::vec3 eje_;              // eje de giro: horizontal, perpendicular al plano del recorrido
    glm::vec3 salida_;           // hacia el sol a las 6:00: en el horizonte, del lado opuesto al pintado
    float     angulo_pintado_;   // la hora (ángulo) en la que el sol pasa por el pintado
    float     angulo_;           // la hora actual (ángulo), en [0°, 360°)
    Reloj     reloj_ {Reloj::Detenido};
};

// --- Funciones libres: el color del sol (decisión 27) -----------------------
// Son puras (no guardan estado): se prueban en tests/main_test_dia_noche.cpp.

// MASA DE AIRE: cuánto aire atraviesa la luz del sol hasta el suelo, relativo
// al que atraviesa con el sol en el cenit: 1 en el cenit, ~40 en el horizonte.
float masa_de_aire(float elevacion_grados);

// Qué parte de la luz llega al suelo, por canal (R, G, B), relativa a la del
// mediodía: e^(-τ·(masa - 1)). Vale (1, 1, 1) en el cenit y, cuando el sol
// baja, cae mucho más rápido en el azul que en el rojo.
glm::vec3 transmitancia_aire(float elevacion_grados);

// Cuánto del sol está encendido: 1 de día y 0 de noche. En el medio, mientras
// el disco (2° de diámetro) se hunde en el horizonte (centro entre +1° y -1°),
// baja suave con smoothstep.
float encendido_sol(float elevacion_grados);

// --- Funciones libres: la noche (paso 2, decisión 28) -------------------------
// OJO: las dos reciben la elevación del SOL (de eso depende cuán de noche es).

// BRILLO DEL CIELO: (1, 1, 1) con el sol a 6° o más; baja en el crepúsculo
// (0,75 en la puesta, ~0,29 a -6°) y desde -12° queda en el mínimo de la
// noche, ~4 % y azulado.
glm::vec3 brillo_cielo(float elevacion_sol_grados);

// Cuánto de la luna está encendida: 0 mientras el sol está a -1° o más arriba
// (todavía ilumina el sol); sube suave hasta 1 con el sol a -3°.
float encendido_luna(float elevacion_sol_grados);

// --- Función libre: el crepúsculo (paso 3, decisiones 29 y 33) ---------------
// También recibe la elevación del SOL.

// PESO DEL CREPÚSCULO: cuánto se mezcla el cielo hacia el degradé naranja
// rosado. 0 con el sol a 10° o más arriba; sube hasta 0,8 en la puesta (0°);
// se queda en 0,8 hasta -4° (el resplandor de después de la puesta); baja a 0
// en -12° (noche cerrada, la misma elevación en la que el cielo llega a su
// mínimo). Vale lo mismo al amanecer: solo depende de la elevación.
float peso_crepusculo(float elevacion_sol_grados);

// --- Función libre: las estrellas (paso 4, decisión 38) ------------------------
// También recibe la elevación del SOL.

// PESO DE LAS ESTRELLAS: cuánto se ven. 0 con el sol a -6° o más arriba (el
// cielo todavía está claro); sube con una curva en S hasta 1 con el sol a
// -12° (noche cerrada) y se queda ahí. A -9°, 0,5. Igual al amanecer.
float peso_estrellas(float elevacion_sol_grados);

// La hora de un reloj de 24 h como texto "hh:mm" ("16:00").
std::string hora_texto(float hora);
