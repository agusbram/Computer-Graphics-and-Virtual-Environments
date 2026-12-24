// Sin #version: la agrega la clase Shader a todas las etapas (ver Shader.cpp).

// -----------------------------------------------------------------------------
// curvatura.glsl — la CURVATURA DE LA TIERRA: código GLSL COMÚN
//                  (Práctico 09, opcional 3; decisiones 42 a 47)
//
// Son las MISMAS cuentas de src/sistemas/escena/Curvatura.cpp, probadas sin ventana en
// tests/main_test_curvatura.cpp, escritas en GLSL: un shader no puede llamar a
// C++. Si se cambia una fórmula allá, hay que cambiarla acá (y al revés).
//
// Se pega ADELANTE del código propio en DOS programas, con el mismo mecanismo
// de la Parte 1 (una lista de archivos por etapa, en main.cpp):
//   - el FONDO, fragment shader:  #version + iluminacion.glsl + curvatura.glsl + fondo.fs
//   - el TERRENO, vertex shader:  #version + curvatura.glsl + terreno.vs
// Así la malla y el suelo continuado se curvan con la MISMA esfera y las MISMAS
// cuentas, escritas una sola vez (decisión 42). Si cada uno tuviera su copia,
// cualquier diferencia se vería como un escalón en el borde de la malla.
//
// LA GEOMETRÍA (el dibujo está en Curvatura.h). La Tierra es una esfera de
// radio R que toca el SUELO (el plano a la altura media del terreno) justo
// debajo del OJO. Todo se mide desde el ojo:
//   h = altura del ojo sobre ese suelo (en fondo.fs, uAlturaOjo);
//   r = distancia HORIZONTAL de un punto al ojo.
// Con R <= 0 (sin curvatura, tecla F1) todas las funciones dan lo mismo que el
// suelo plano de antes.
//
// PRECISIÓN. R = 637 100 u y R² ≈ 4·10¹¹: un float guarda ~7 cifras y, a ese
// tamaño, entre dos float vecinos hay 32 768. Las fórmulas "del libro" restan
// dos números enormes casi iguales y pierden las cifras. Acá se escriben
// "multiplicando por el conjugado", sin esa resta (las cuentas, con números, en
// Curvatura.cpp y en el test).
// -----------------------------------------------------------------------------

// UNIFORM: el radio de la Tierra con el que se dibuja, en unidades de escena
// (1 u = 10 m): 637 100 (6371 km), 0 = sin curvatura (la Tierra plana de antes)
// o 12 742 en el modo exagerado (tecla F1, decisión 46). Lo envía main en cada
// cuadro (luz.radio_tierra, struct Iluminacion) a los programas que incluyen
// este archivo.
uniform float uRadioTierra;

// CAÍDA: cuánto está la esfera por DEBAJO del suelo plano a la distancia
// horizontal r del ojo:  R − √(R² − r²) = r² / (R + √(R² − r²)).
// La segunda forma es la misma cuenta "con el conjugado": la raíz se suma en
// lugar de restarse. 0 debajo del ojo; 51 m (5,14 u) en el borde del clipmap
// con el radio real, 2,6 km con el exagerado. (Igual que caida() de C++.)
float caida(float r)
{
    float R = uRadioTierra;
    if (R <= 0.0) {
        return 0.0;               // sin curvatura: el plano de siempre
    }
    r = min(r, R);                // más allá de R no hay esfera debajo (no pasa: es por la raíz)
    return r * r / (R + sqrt(R * R - r * r));
}

// VERTICAL LOCAL: hacia dónde es "arriba" en el punto de la esfera que está a
// un desplazamiento horizontal `desde_el_ojo` (x, y) del ojo: la dirección
// desde el centro de la Tierra, (x, y, √(R² − r²)), unitaria. Debajo del ojo
// es (0, 0, 1); en el borde del clipmap se inclina 0,23° (11,6° con la Tierra
// exagerada). Es la NORMAL de la esfera en ese punto. (Igual que en C++.)
vec3 vertical_local(vec2 desde_el_ojo)
{
    float R = uRadioTierra;
    if (R <= 0.0) {
        return vec3(0.0, 0.0, 1.0);   // Tierra plana: arriba es Z en todos lados
    }
    float r = min(length(desde_el_ojo), R);
    return normalize(vec3(desde_el_ojo, sqrt(max(R * R - r * r, 0.0))));
}

// Inclina una normal del suelo PLANO para que quede igual respecto de la
// esfera: el giro más corto que lleva z = (0, 0, 1) a la vertical local u
// (fórmula de Rodrigues, explicada en Curvatura.cpp):
//   e = z × u = (−u.y, u.x, 0)     (su largo es el seno del ángulo)
//   n' = n + e × n + e × (e × n) / (1 + u.z)
// Debajo del ojo, o sin curvatura, u = z, e = 0 y n no cambia.
vec3 inclinar_normal(vec3 n, vec2 desde_el_ojo)
{
    vec3 u = vertical_local(desde_el_ojo);
    vec3 e = vec3(-u.y, u.x, 0.0);
    return n + cross(e, n) + cross(e, cross(e, n)) / (1.0 + u.z);
}

// EL SENO del horizonte real con el ojo a una altura h: la componente z de la
// dirección (unitaria) que pasa rozando la esfera. Es NEGATIVO: el horizonte
// está DEBAJO de la horizontal (a 5 km, −0,0396 = −sen 2,27°). En el
// triángulo centro–ojo–punto de contacto: sen θ = √(h·(2R + h)) / (R + h).
// Sin curvatura (o con el ojo en el suelo), 0: el horizonte a la altura del
// ojo. (Igual que horizonte_seno() de C++.)
float seno_horizonte(float h)
{
    float R = uRadioTierra;
    if (R <= 0.0 || h <= 0.0) {
        return 0.0;
    }
    return -sqrt(h * (2.0 * R + h)) / (R + h);
}

// EL RAYO CONTRA LA ESFERA: la distancia t del ojo al suelo por un rayo de
// dirección d (unitaria, Z arriba), con el ojo a una altura h. El punto que se
// ve es ojo + t·d. Devuelve un número NEGATIVO si el rayo no toca el suelo:
// mira hacia arriba, o pasa por encima del horizonte real (ahí se ve cielo).
// (Igual que distancia_al_suelo() de C++; la deducción está allá.)
//   Con el centro R + h más abajo del ojo, |ojo + t·d − centro| = R da
//   t² + 2·b·t + c = 0, con  b = (R + h)·d.z   y   c = h·(2R + h)
//   (c sin restar (R + h)² − R², dos números de 4·10¹¹). La raíz chica, el
//   primer choque, es −b − √(b² − c) = c / (−b + √(b² − c)): la segunda forma
//   SUMA dos positivos en lugar de restar dos casi iguales.
float distancia_al_suelo(vec3 d, float h)
{
    float R = uRadioTierra;
    if (h <= 0.0) {
        return -1.0;              // el ojo en el suelo o debajo: sin suelo continuado (como antes)
    }
    if (R <= 0.0) {
        // Sin curvatura: el PLANO de antes (P08, Parte 5): t = h / (−d.z).
        // Como antes, max(..., 1e-4) evita dividir por casi 0 en el horizonte.
        return (d.z < 0.0) ? h / max(-d.z, 1.0e-4) : -1.0;
    }
    float b = (R + h) * d.z;
    float c = h * (2.0 * R + h);
    float D = b * b - c;          // discriminante (dividido por 4)
    // b >= 0: el rayo va horizontal o sube (el suelo queda detrás).
    // D < 0: el rayo pasa POR ENCIMA de la esfera (entre el horizonte real y
    // la horizontal: cielo, decisión 43).
    if (b >= 0.0 || D < 0.0) {
        return -1.0;
    }
    return c / (-b + sqrt(D));
}
