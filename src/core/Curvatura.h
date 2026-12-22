// -----------------------------------------------------------------------------
// Curvatura.h — la CURVATURA DE LA TIERRA (Práctico 09, opcional 3)
//
// EL PROBLEMA (Practico09-Pendientes.md, sección 8). Pasado el borde del
// clipmap, el suelo continuado es un PLANO infinito. La línea donde un plano
// infinito se junta con el cielo está SIEMPRE a la altura del ojo: al subir, el
// horizonte no baja y no se nota la altura. En la realidad la Tierra es una
// esfera y el horizonte baja: ~1° a 1 km de altura, ~2,3° a 5 km, ~3,2° a 10 km.
//
// SOLO ES VISUAL: el FDM sigue volando sobre una Tierra plana (la consigna no
// deja tocar su física). Lo que se curva es lo que se DIBUJA: la malla del
// terreno (terreno.vs) y el suelo continuado (fondo.fs).
//
// Este módulo tiene las CUENTAS, como funciones puras (solo glm, sin OpenGL):
// se prueban sin ventana en tests/main_test_curvatura.cpp. Los shaders no
// pueden llamar a C++, así que repiten las MISMAS fórmulas (comentadas "igual
// que Curvatura.cpp"). main usa este módulo para el radio de cada modo de la
// tecla F1 y para el informe por consola.
//
// LA GEOMETRÍA. Todo se mide desde el OJO:
//   - el ojo está a una altura h sobre el SUELO: el plano a la altura media del
//     terreno, el mismo del suelo continuado (ParametrosFondo::altura_ojo);
//   - la Tierra es una esfera de radio R que TOCA ese plano justo debajo del
//     ojo: su centro está R más abajo de ese punto;
//   - a una distancia horizontal r del ojo, la esfera ya bajó caida(r) por
//     debajo del plano.
//
//                         ojo
//                          |  h
//     plano ───────────────●────────────────  (el suelo plano de antes)
//                   ·      |      ·    ┐
//              ·           |           ·   ┘ caida(r), a la distancia r
//                          |  R
//                       centro
//
// Decisiones (42 a 47, Practico09-Decisiones.md). Las de este módulo:
//   42. TODO se curva con la MISMA esfera: el suelo continuado (el rayo choca
//       con la esfera: distancia_al_suelo) y la malla (cada vértice baja
//       caida(r) y su normal se inclina: inclinar_normal). Posición y normal,
//       en los dos: si la malla y el suelo continuado usaran cuentas distintas,
//       en el borde de la malla quedaría un escalón o un borde de luz.
//   46. Tecla F1 con tres modos: real / sin curvatura / exagerada (radio_tierra).
//   47. Las cuentas en un módulo propio, sin dependencias, con su test.
// (43 y 44, qué se ve entre el horizonte real y la altura del ojo y dónde
// arranca la bruma, son de fondo.fs; 45, el sol que NO se pone más tarde visto
// desde arriba, es de DiaNoche, que sigue sin saber la altura.)
//
// UNIDADES: todo en unidades de escena (1 u = 10 m), igual que las posiciones.
// R <= 0 quiere decir "sin curvatura" (Tierra plana): todas las funciones dan
// lo mismo que el suelo plano de antes.
//
// PRECISIÓN. R = 637 100 u, así que R² ≈ 4·10¹¹, y un float guarda unas 7
// cifras: entre dos float vecinos de ese tamaño hay 32 768. Las fórmulas "del
// libro" restan dos números enormes y casi iguales (R − √(R² − r²), o
// |ojo − centro|² − R²) y pierden casi todas las cifras. Acá se escriben de
// otra forma (multiplicando por el CONJUGADO), sin esa resta: dan el valor
// exacto en float. El test compara las dos con números.
// -----------------------------------------------------------------------------

#pragma once

#include <glm/glm.hpp>   // glm::vec2, vec3: desplazamientos, direcciones y normales

// --- Los modos de la tecla F1 (decisión 46), en el orden en que los recorre ---
//   Real      : la Tierra de verdad (R = 6371 km).
//   Sin       : sin curvatura (Tierra plana): la escena de antes, para comparar.
//   Exagerada : una Tierra 50 veces más chica (R = 127 km). A 5 km de altura el
//               horizonte baja 16° en lugar de 2,3°. Es para VERIFICAR: con el
//               radio real, que la malla y el suelo continuado coincidan no se
//               ve a ojo (son 51 m a 25 km, bajo la niebla); con este, cualquier
//               diferencia salta a la vista (como el modo "trampa" de la tecla I).
enum class ModoCurvatura { Real, Sin, Exagerada };

// El radio de la Tierra de cada modo, en unidades de escena:
//   Real -> 637 100 u      Sin -> 0      Exagerada -> 12 742 u
float radio_tierra(ModoCurvatura modo);

// --- La malla del terreno (decisión 42) --------------------------------------

// CAÍDA: a una distancia HORIZONTAL r del ojo, cuánto está la esfera por
// debajo del plano: R − √(R² − r²), escrita de forma estable. En el borde del
// clipmap (r = 2560 u) son 5,14 u = 51 m con el radio real (260 u con el
// exagerado). Debajo del ojo (r = 0), 0. Sin curvatura (R <= 0), 0 siempre.
float caida(float r, float R);

// La VERTICAL LOCAL: hacia dónde es "arriba" en el punto de la esfera que está
// a un desplazamiento horizontal `desde_el_ojo` (x, y) del ojo. Es la dirección
// del centro de la Tierra a ese punto (unitaria). Debajo del ojo es (0, 0, 1);
// cuanto más lejos, más se inclina hacia afuera: en el borde del clipmap,
// 0,23° con el radio real y 11,6° con el exagerado.
glm::vec3 vertical_local(const glm::vec2& desde_el_ojo, float R);

// Inclina una normal del suelo PLANO para que quede igual RESPECTO DE LA
// ESFERA: le aplica el giro más corto que lleva (0, 0, 1) a la vertical local
// de ese punto. Una cara horizontal queda mirando hacia la vertical local; una
// ladera sigue igual de inclinada, pero respecto de esa vertical. Debajo del
// ojo, o sin curvatura, no cambia nada.
glm::vec3 inclinar_normal(const glm::vec3& n, const glm::vec2& desde_el_ojo, float R);

// --- El horizonte -------------------------------------------------------------
// Las dos reciben la altura h del ojo sobre el suelo (u).

// Cuánto BAJA el horizonte: el ángulo, en grados, entre la horizontal y la
// visual que pasa rozando la esfera. A 5 km (h = 500 u), 2,27°. Sin curvatura
// (o con el ojo en el suelo), 0.
float horizonte_depresion_grados(float h, float R);

// A qué distancia está el horizonte (en línea recta del ojo al punto donde la
// visual roza la esfera), en u. A 5 km, 25 250 u (252 km). Sin curvatura no hay
// horizonte: devuelve infinito.
float horizonte_distancia(float h, float R);

// El SENO de la elevación del horizonte real: negativo, porque está debajo de
// la horizontal (a 5 km, −0,0396 = −sen 2,27°). Es la componente z de la
// dirección (unitaria) que roza la esfera: fondo.fs la compara con d.z, sin
// calcular ángulos. Sin curvatura (o con el ojo en el suelo), 0.
float horizonte_seno(float h, float R);

// --- El suelo continuado: el rayo contra la esfera (decisión 42) -------------
// La distancia t del ojo al suelo por un rayo con dirección d (unitaria,
// Z arriba): el punto que se ve es ojo + t·d. Con el ojo a una altura h sobre
// el suelo. Devuelve un número NEGATIVO si el rayo no toca el suelo: mira hacia
// arriba o pasa por encima del horizonte real (ahí se ve cielo). Sin curvatura
// es el plano de antes, h / (−d.z). Con el ojo en el suelo o debajo (h <= 0),
// no hay suelo continuado (como antes).
float distancia_al_suelo(const glm::vec3& d, float h, float R);
