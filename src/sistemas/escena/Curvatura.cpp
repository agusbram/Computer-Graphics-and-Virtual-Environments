// -----------------------------------------------------------------------------
// Curvatura.cpp — las cuentas de la curvatura de la Tierra
//                 (Práctico 09, opcional 3; ver Curvatura.h)
//
// terreno.vs y fondo.fs repiten estas MISMAS fórmulas: si se cambia una acá,
// hay que cambiarla también allá (y al revés).
// -----------------------------------------------------------------------------

#include "sistemas/escena/Curvatura.h"  // la declaración que se implementa acá

#include <algorithm>          // std::min, std::max
#include <cmath>              // std::sqrt, std::atan
#include <limits>             // std::numeric_limits: el horizonte "infinito" de la Tierra plana

namespace {

// El radio medio de la Tierra: 6371 km = 6 371 000 m, y 1 u = 10 m.
constexpr float kRadioTierra = 637100.0f;   // u

// Decisión 46: el modo exagerado usa una Tierra 50 veces más chica (127 km de
// radio). ¿Por qué 50? A la altura con la que arranca el avión (5 km) el
// horizonte baja 16°: se ve enseguida. Y el borde del clipmap (2560 u) queda a
// un 20 % del radio: la malla se curva mucho, pero sigue siendo "un pedazo de
// esfera" (con un factor mucho mayor, la malla daría la vuelta).
constexpr float kFactorExagerado = 50.0f;

} // namespace

float radio_tierra(ModoCurvatura modo)
{
    switch (modo) {
        case ModoCurvatura::Real:      return kRadioTierra;
        case ModoCurvatura::Sin:       return 0.0f;
        case ModoCurvatura::Exagerada: return kRadioTierra / kFactorExagerado;
    }
    return kRadioTierra;   // no se llega (el switch cubre todos los modos)
}

// =============================================================================
// La malla del terreno
// =============================================================================

float caida(float r, float R)
{
    if (R <= 0.0f) {
        return 0.0f;                    // sin curvatura: el plano de siempre
    }
    // Más allá de r = R no hay esfera debajo (el clipmap llega a 0,3·R en el
    // modo exagerado, así que no pasa; es solo para que la raíz no sea de un
    // número negativo).
    r = std::min(r, R);
    // El punto de la esfera a la distancia horizontal r está a √(R² − r²) por
    // encima del centro; el plano (el tope de la esfera), a R. La caída es la
    // diferencia:
    //     caída = R − √(R² − r²)
    // PERO así resta dos números casi iguales: con R = 637 100 y r = 2560,
    // √(R² − r²) = 637 094,857, y en float los números de ese tamaño van de a
    // 0,0625: la resta da 5,125 en lugar de 5,1433 (18 cm de error), y solo
    // puede cambiar de a escalones de 6 cm (al moverse el avión, los vértices
    // lejanos saltarían).
    // Multiplicando y dividiendo por el CONJUGADO, R + √(R² − r²):
    //     (R − √(R² − r²)) · (R + √(R² − r²)) = R² − (R² − r²) = r²
    //     caída = r² / (R + √(R² − r²))
    // Ahora la raíz se SUMA: su error (unos centésimos) es nada al lado de
    // 1 274 195. Da 5,143326, el valor exacto. (Para r chico frente a R es
    // casi r² / (2R), la aproximación de los pendientes; con el radio
    // exagerado esa aproximación ya se aleja 2,6 u de la esfera en el borde:
    // por eso se usa la exacta.)
    return r * r / (R + std::sqrt(R * R - r * r));
}

glm::vec3 vertical_local(const glm::vec2& desde_el_ojo, float R)
{
    if (R <= 0.0f) {
        return glm::vec3(0.0f, 0.0f, 1.0f);   // Tierra plana: "arriba" es Z en todos lados
    }
    // El centro de la Tierra está debajo del ojo. El punto de la esfera que
    // está a un desplazamiento horizontal (x, y) del ojo, visto desde el
    // centro, es (x, y, √(R² − r²)): mide R. La vertical local es esa
    // dirección. (normalize la deja unitaria aunque la raíz tenga redondeo.)
    const float r = std::min(glm::length(desde_el_ojo), R);
    return glm::normalize(glm::vec3(desde_el_ojo, std::sqrt(std::max(R * R - r * r, 0.0f))));
}

glm::vec3 inclinar_normal(const glm::vec3& n, const glm::vec2& desde_el_ojo, float R)
{
    // u = a dónde tiene que ir a parar (0, 0, 1): la vertical local.
    const glm::vec3 u = vertical_local(desde_el_ojo, R);
    // El giro MÁS CORTO de z = (0, 0, 1) a u (fórmula de Rodrigues):
    //   - el eje es e = z × u = (−u.y, u.x, 0); su largo es el seno del ángulo;
    //   - el coseno del ángulo es c = z · u = u.z.
    // La matriz del giro es I + [e]× + [e]×² / (1 + c), donde [e]× v = e × v.
    // Aplicada a n:
    //   n' = n + e × n + e × (e × n) / (1 + c)
    // Comprobación con n = z: e × z = (u.x, u.y, 0) y e × (e × z) =
    // (0, 0, −(u.x² + u.y²)) = (0, 0, −(1 − u.z²)); dividido por (1 + u.z) da
    // (0, 0, −(1 − u.z)). Sumando: (u.x, u.y, u.z) = u. Bien.
    // Debajo del ojo (o sin curvatura) u = z, e = 0 y n no cambia. (1 + c no
    // llega a 0: haría falta u = −z, el "arriba" dado vuelta.)
    const glm::vec3 e(-u.y, u.x, 0.0f);
    return n + glm::cross(e, n) + glm::cross(e, glm::cross(e, n)) / (1.0f + u.z);
}

// =============================================================================
// El horizonte
// =============================================================================

float horizonte_depresion_grados(float h, float R)
{
    if (R <= 0.0f || h <= 0.0f) {
        return 0.0f;   // Tierra plana (o el ojo en el suelo): el horizonte, a la altura del ojo
    }
    // La visual que ROZA la esfera es tangente: en el punto donde la toca, es
    // perpendicular al radio. Queda un triángulo rectángulo con hipotenusa
    // R + h (del centro al ojo), un cateto R (del centro al punto) y el otro
    // cateto, la visual, de largo √((R + h)² − R²) = √(h·(2R + h)). El ángulo
    // θ que buscamos (entre la horizontal del ojo y la visual) es el mismo que
    // el del centro, entre el radio al ojo y el radio al punto, y tiene
    //     tan θ = √(h·(2R + h)) / R
    // (h·(2R + h) en vez de (R + h)² − R²: la misma cuenta, sin restar dos
    // números enormes; ver Curvatura.h, "PRECISIÓN".)
    return glm::degrees(std::atan(std::sqrt(h * (2.0f * R + h)) / R));
}

float horizonte_distancia(float h, float R)
{
    if (R <= 0.0f) {
        return std::numeric_limits<float>::infinity();   // un plano no tiene horizonte
    }
    if (h <= 0.0f) {
        return 0.0f;
    }
    // El cateto del triángulo de arriba: la visual del ojo al punto donde roza.
    // Con h chico frente a R es casi √(2·R·h) (la fórmula de los pendientes).
    return std::sqrt(h * (2.0f * R + h));
}

float horizonte_seno(float h, float R)
{
    if (R <= 0.0f || h <= 0.0f) {
        return 0.0f;   // el horizonte, a la altura del ojo
    }
    // En el mismo triángulo: sen θ = cateto opuesto / hipotenusa =
    // √(h·(2R + h)) / (R + h). Con signo negativo: el horizonte está DEBAJO.
    // Es justo el borde de distancia_al_suelo: un rayo con d.z más abajo que
    // esto toca la esfera (b² > c) y uno más arriba pasa por encima (b² < c),
    // porque b² = c es (R + h)²·d.z² = h·(2R + h).
    return -std::sqrt(h * (2.0f * R + h)) / (R + h);
}

// =============================================================================
// El suelo continuado: el rayo contra la esfera
// =============================================================================

float distancia_al_suelo(const glm::vec3& d, float h, float R)
{
    if (h <= 0.0f) {
        return -1.0f;   // el ojo en el suelo o debajo: sin suelo continuado (como antes)
    }
    if (R <= 0.0f) {
        // Sin curvatura, el PLANO de antes (P08, Parte 5): ojo.z + t·d.z =
        // suelo -> t = h / (−d.z). Solo si el rayo baja. Como antes, max(...,
        // 1e-4) evita dividir por casi 0 justo en el horizonte (daría infinito).
        return (d.z < 0.0f) ? h / std::max(-d.z, 1.0e-4f) : -1.0f;
    }
    // EL RAYO: P(t) = ojo + t·d. EL CENTRO: C = ojo − (0, 0, R + h). P toca la
    // esfera cuando |P − C| = R. Con P − C = (0, 0, R + h) + t·d y |d| = 1:
    //     t² + 2·t·(R + h)·d.z + (R + h)² − R² = 0
    // Es una cuadrática t² + 2·b·t + c = 0, con
    //     b = (R + h)·d.z
    //     c = (R + h)² − R² = h·(2R + h)
    // ¡c sin restar dos números enormes! (R + h)² y R² valen ~4·10¹¹ y, en
    // float, cada uno tiene un error de hasta 16 384: con el ojo a 5 m del
    // suelo (h = 0,5 u), c = 637 100 y su error podría llegar al 5 % (medido:
    // mirando 5° abajo, la distancia t sale un 2,9 % mal).
    const float b = (R + h) * d.z;
    const float c = h * (2.0f * R + h);
    const float D = b * b - c;            // el discriminante (dividido por 4)
    // Las raíces son t = −b ± √D. Su producto es c > 0 y su suma, −2b:
    //   - si b >= 0 (el rayo va horizontal o sube), las dos son negativas (o no
    //     existen): el suelo queda detrás, no se ve;
    //   - si D < 0, no hay raíces: el rayo pasa POR ENCIMA de la esfera. Es lo
    //     que pasa entre el horizonte real y la altura del ojo (decisión 43:
    //     ahí se ve cielo).
    if (b >= 0.0f || D < 0.0f) {
        return -1.0f;
    }
    // La raíz CHICA (el primer choque) es t = −b − √D. Mirando hacia abajo, b
    // y √D son casi iguales (los dos, casi R): la resta vuelve a perder las
    // cifras (con el ojo a 5 m y mirando 45° abajo, 1,6 % de error, y de a
    // escalones). Multiplicando por el conjugado (−b + √D), como en caida():
    //     (−b − √D)·(−b + √D) = b² − D = c   ->   t = c / (−b + √D)
    // Ahora se SUMAN dos números positivos: exacta en float.
    return c / (-b + std::sqrt(D));
}
