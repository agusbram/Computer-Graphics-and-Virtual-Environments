// -----------------------------------------------------------------------------
// main_test_curvatura.cpp — prueba de la CURVATURA DE LA TIERRA
//                           (Práctico 09, opcional 3; decisiones 42 a 47)
//
// Verifica por cálculo, sin dibujar nada (Curvatura no usa OpenGL):
//   1. Los MODOS de la tecla F1 (decisión 46): el radio real, 0 (Tierra plana)
//      y el exagerado (50 veces más chico).
//   2. La CAÍDA de la malla: 0 debajo del ojo, 51 m en el borde del clipmap; y
//      por qué se escribe "con el conjugado": la fórmula del libro, en float,
//      se equivoca 18 cm y va de a escalones.
//   3. El HORIZONTE: cuánto baja y a qué distancia está (1, 5 y 10 km).
//   4. El RAYO contra la esfera (el suelo continuado): toca debajo del
//      horizonte real y no por encima, el punto que toca está sobre la esfera,
//      sin curvatura es el plano de antes; y la fórmula del libro, con el ojo a
//      5 m del suelo, se equivoca hasta un 2,9 %.
//   5. La NORMAL inclinada: (0, 0, 1) va a la vertical local, el largo y el
//      ángulo con la vertical no cambian.
//   6. La malla y el suelo continuado COINCIDEN (decisión 42): el vértice que
//      baja caida(r) queda sobre la esfera, el rayo que va hacia él lo toca ahí
//      mismo, y su normal es la de la esfera. (Con la Tierra exagerada, la
//      esquina del clipmap queda detrás del horizonte: el rayo choca antes.)
// Los valores "exactos" se calculan acá con double (unas 16 cifras).
//
// Compilar y correr (desde la raíz del proyecto; es UNA sola línea):
//   g++ -std=c++17 -Wall -Wextra -I./src src/sistemas/escena/Curvatura.cpp tests/main_test_curvatura.cpp -o build/test_curvatura && ./build/test_curvatura
// -----------------------------------------------------------------------------

#include <cmath>             // std::fabs, std::sqrt, std::sin, std::isinf
#include <cstdlib>           // EXIT_SUCCESS, EXIT_FAILURE
#include <initializer_list>  // los for sobre listas entre llaves: for (float r : {500.0f, ...})
#include <iomanip>           // std::setprecision: los números de las comparaciones
#include <iostream>          // std::cout

#include <glm/glm.hpp> // glm::vec2, vec3, length, dot, normalize, radians, degrees

#include "sistemas/escena/Curvatura.h"  // ModoCurvatura, radio_tierra, caida, vertical_local, inclinar_normal,
                              // horizonte_depresion_grados, horizonte_distancia, distancia_al_suelo

static int fallas = 0;

static void verificar(bool ok, const char* texto)
{
    std::cout << (ok ? "  [OK]   " : "  [FALLA] ") << texto << std::endl;
    if (!ok) {
        ++fallas;
    }
}

static bool cerca(double a, double b, double tol)
{
    return std::fabs(a - b) <= tol;
}

static bool cerca(const glm::vec3& a, const glm::vec3& b, float tol)
{
    return glm::length(a - b) <= tol;
}

// Una dirección unitaria que BAJA `grados` por debajo de la horizontal, hacia +X.
static glm::vec3 mirando_abajo(float grados)
{
    const float a = glm::radians(grados);
    return glm::vec3(std::cos(a), 0.0f, -std::sin(a));
}

// --- Las fórmulas "del libro", tal cual, en float: SOLO para comparar ---------
// La caída como R − √(R² − r²).
static float caida_libro(float r, float R)
{
    return R - std::sqrt(R * R - r * r);
}

// El rayo contra la esfera como en cualquier apunte: oc = ojo − centro,
// c = |oc|² − R² y la raíz chica t = −b − √(b² − c).
static float distancia_libro(const glm::vec3& d, float h, float R)
{
    const glm::vec3 oc(0.0f, 0.0f, R + h);   // ojo − centro (el centro está R + h más abajo)
    const float b = glm::dot(oc, d);
    const float c = glm::dot(oc, oc) - R * R;
    return -b - std::sqrt(b * b - c);
}

// --- Las cuentas EXACTAS, en double (la referencia) ----------------------------
static double caida_exacta(double r, double R)
{
    return R - std::sqrt(R * R - r * r);   // en double sobran cifras: la resta no molesta
}

static double distancia_exacta(const glm::vec3& d, double h, double R)
{
    const double b = (R + h) * d.z;
    const double c = h * (2.0 * R + h);
    return c / (-b + std::sqrt(b * b - c));
}

// La distancia (en double) del punto ojo + t·d al CENTRO de la Tierra, menos R:
// 0 si el punto está sobre la esfera. El ojo está en (0, 0, h) y el centro en
// (0, 0, −R).
static double fuera_de_la_esfera(const glm::vec3& d, double t, double h, double R)
{
    const double x = t * d.x;
    const double y = t * d.y;
    const double z = h + t * d.z + R;   // altura del punto respecto del centro
    return std::sqrt(x * x + y * y + z * z) - R;
}

int main()
{
    std::cout << std::fixed;
    const float R_real = radio_tierra(ModoCurvatura::Real);
    const float R_exag = radio_tierra(ModoCurvatura::Exagerada);
    const float borde  = 2560.0f;   // u: del centro al borde del clipmap (5120 u de lado)

    // -------------------------------------------------------------------------
    std::cout << "1. Los modos de la tecla F1 (decision 46)" << std::endl;
    verificar(R_real == 637100.0f, "real: R = 637 100 u (6371 km)");
    verificar(radio_tierra(ModoCurvatura::Sin) == 0.0f, "sin curvatura: R = 0 (Tierra plana)");
    verificar(cerca(R_exag, 12742.0, 1.0e-3), "exagerada: R = 12 742 u (127 km, 50 veces mas chica)");

    // -------------------------------------------------------------------------
    std::cout << "2. La caida de la malla (decision 42)" << std::endl;
    verificar(caida(0.0f, R_real) == 0.0f && caida(0.0f, R_exag) == 0.0f,
              "debajo del ojo no baja nada (la altura sobre el terreno no cambia)");
    verificar(caida(borde, 0.0f) == 0.0f && caida(100000.0f, 0.0f) == 0.0f,
              "sin curvatura no baja nada, a ninguna distancia");
    const double exacta_borde = caida_exacta(borde, R_real);
    verificar(cerca(caida(borde, R_real), exacta_borde, 1.0e-4),
              "en el borde del clipmap (25,6 km) baja 5,143 u = 51 m");
    verificar(cerca(caida(borde, R_exag), caida_exacta(borde, R_exag), 1.0e-3),
              "con la exagerada, 259,8 u = 2,6 km");
    // Por qué "con el conjugado": la del libro resta dos números de ~637 095 y
    // en float esos números van de a 0,0625.
    const float  libro   = caida_libro(borde, R_real);
    const double err_est = std::fabs(caida(borde, R_real) - exacta_borde);
    const double err_lib = std::fabs(libro - exacta_borde);
    std::cout << std::setprecision(6)
              << "         en el borde: exacta " << exacta_borde << " u, estable "
              << caida(borde, R_real) << " u (error " << std::setprecision(7) << err_est
              << "), del libro " << std::setprecision(6) << libro << " u (error " << err_lib << ")"
              << std::endl;
    verificar(err_est < 1.0e-4 && err_lib > 0.01,
              "la estable da el valor exacto en float; la del libro se equivoca ~18 cm");
    // La aproximación r²/(2R) de los pendientes: sirve con el radio real, no
    // con el exagerado (por eso la malla usa la exacta).
    verificar(cerca(caida(borde, R_real), borde * borde / (2.0 * R_real), 1.0e-3)
                  && std::fabs(caida(borde, R_exag) - borde * borde / (2.0 * R_exag)) > 2.0,
              "r2/(2R) alcanza con el radio real; con el exagerado se aleja 2,6 u (se usa la exacta)");

    // -------------------------------------------------------------------------
    std::cout << "3. El horizonte" << std::endl;
    verificar(cerca(horizonte_depresion_grados(100.0f, R_real), 1.015, 0.002)
                  && cerca(horizonte_distancia(100.0f, R_real), 11288.5, 1.0),
              "a 1 km baja 1,0 grados y esta a 113 km");
    verificar(cerca(horizonte_depresion_grados(500.0f, R_real), 2.269, 0.002)
                  && cerca(horizonte_distancia(500.0f, R_real), 25245.8, 1.0),
              "a 5 km baja 2,3 grados y esta a 252 km");
    verificar(cerca(horizonte_depresion_grados(1000.0f, R_real), 3.208, 0.002)
                  && cerca(horizonte_distancia(1000.0f, R_real), 35710.0, 1.0),
              "a 10 km baja 3,2 grados y esta a 357 km");
    verificar(horizonte_depresion_grados(15.0f, R_real) < 0.4f,
              "en vuelo bajo (150 m) baja menos de 0,4 grados: casi no se nota");
    verificar(cerca(horizonte_depresion_grados(500.0f, R_exag), 15.80, 0.01),
              "con la exagerada, a 5 km baja 15,8 grados");
    verificar(horizonte_depresion_grados(500.0f, 0.0f) == 0.0f
                  && std::isinf(horizonte_distancia(500.0f, 0.0f)),
              "sin curvatura el horizonte queda a la altura del ojo, infinitamente lejos");
    // El seno del horizonte (lo usa fondo.fs para la bruma, decisión 44): es
    // -sen(depresión) y es EXACTAMENTE el borde del rayo: un poquito más abajo
    // toca el suelo, un poquito más arriba no.
    bool seno_ok = true;
    for (float R : {R_real, R_exag}) {
        for (float h : {15.0f, 500.0f, 1000.0f}) {
            const float z  = horizonte_seno(h, R);
            const float dz = std::fabs(z) * 1.0e-3f;   // 0,1 % más arriba / más abajo
            const glm::vec3 debajo(std::sqrt(1.0f - (z - dz) * (z - dz)), 0.0f, z - dz);
            const glm::vec3 encima(std::sqrt(1.0f - (z + dz) * (z + dz)), 0.0f, z + dz);
            if (!cerca(z, -std::sin(glm::radians(horizonte_depresion_grados(h, R))), 1.0e-6)
                || distancia_al_suelo(debajo, h, R) <= 0.0f
                || distancia_al_suelo(encima, h, R) > 0.0f) {
                seno_ok = false;
            }
        }
    }
    verificar(seno_ok && horizonte_seno(500.0f, 0.0f) == 0.0f && cerca(horizonte_seno(500.0f, R_real), -0.0396, 1.0e-4),
              "el seno del horizonte (-0,0396 a 5 km) es justo donde el rayo empieza a tocar el suelo");

    // -------------------------------------------------------------------------
    std::cout << "4. El rayo contra la esfera: el suelo continuado (decision 42)" << std::endl;
    const glm::vec3 abajo(0.0f, 0.0f, -1.0f);
    verificar(cerca(distancia_al_suelo(abajo, 500.0f, R_real), 500.0, 1.0e-3)
                  && cerca(distancia_al_suelo(abajo, 15.0f, R_real), 15.0, 1.0e-4)
                  && cerca(distancia_al_suelo(abajo, 0.5f, R_real), 0.5, 1.0e-6),
              "mirando justo abajo, la distancia es la altura (a 5 km, a 150 m y a 5 m)");
    const glm::vec3 horizontal = glm::normalize(glm::vec3(1.0f, 1.0f, 0.0f));
    const glm::vec3 arriba     = glm::normalize(glm::vec3(1.0f, 0.0f, 0.3f));
    verificar(distancia_al_suelo(horizontal, 500.0f, R_real) < 0.0f
                  && distancia_al_suelo(arriba, 500.0f, R_real) < 0.0f
                  && distancia_al_suelo(horizontal, 500.0f, 0.0f) < 0.0f
                  && distancia_al_suelo(arriba, 500.0f, R_exag) < 0.0f,
              "mirando horizontal o hacia arriba no toca el suelo (se ve cielo)");
    verificar(cerca(distancia_al_suelo(mirando_abajo(45.0f), 500.0f, 0.0f), 707.1068, 1.0e-3),
              "sin curvatura es el plano de antes: h / sen(45 grados) = 707,1 u");
    // El horizonte real, a 5 km, está a -2,27 grados: un poco más abajo toca la
    // esfera; un poco más arriba (todavía debajo de la horizontal) pasa por
    // encima. Con el plano, en cambio, cualquier rayo que baja lo toca.
    verificar(distancia_al_suelo(mirando_abajo(2.30f), 500.0f, R_real) > 0.0f
                  && distancia_al_suelo(mirando_abajo(2.24f), 500.0f, R_real) < 0.0f
                  && distancia_al_suelo(mirando_abajo(2.24f), 500.0f, 0.0f) > 0.0f,
              "a 5 km: a -2,30 grados toca el suelo; a -2,24 ya no (cielo), aunque el plano si");
    bool sobre_la_esfera = true;
    for (float grados : {90.0f, 45.0f, 11.0f, 3.0f, 2.3f}) {
        const glm::vec3 d = mirando_abajo(grados);
        const float t = distancia_al_suelo(d, 500.0f, R_real);
        if (t <= 0.0f || std::fabs(fuera_de_la_esfera(d, t, 500.0, R_real)) > 0.01) {
            sobre_la_esfera = false;
        }
    }
    for (float grados : {90.0f, 45.0f, 20.0f, 16.0f}) {
        const glm::vec3 d = mirando_abajo(grados);
        const float t = distancia_al_suelo(d, 500.0f, R_exag);
        if (t <= 0.0f || std::fabs(fuera_de_la_esfera(d, t, 500.0, R_exag)) > 0.01) {
            sobre_la_esfera = false;
        }
    }
    verificar(sobre_la_esfera, "el punto que toca esta sobre la esfera (a menos de 1 cm), con los dos radios");
    // Por qué la fórmula estable: con el ojo a 5 m del suelo (h = 0,5 u).
    bool estable_mejor = true;
    for (float grados : {45.0f, 5.0f}) {
        const glm::vec3 d   = mirando_abajo(grados);
        const double    ex  = distancia_exacta(d, 0.5, R_real);
        const double    est = distancia_al_suelo(d, 0.5f, R_real);
        const double    lib = distancia_libro(d, 0.5f, R_real);
        const double    e_est = std::fabs(est - ex) / ex * 100.0;
        const double    e_lib = std::fabs(lib - ex) / ex * 100.0;
        std::cout << std::setprecision(6) << "         ojo a 5 m, mirando " << static_cast<int>(grados)
                  << " grados abajo: exacta " << ex << " u, estable " << est << " u ("
                  << std::setprecision(5) << e_est << " %), del libro " << std::setprecision(6)
                  << lib << " u (" << std::setprecision(2) << e_lib << " %)" << std::endl;
        if (e_est > 1.0e-3 || e_lib < 1.0) {
            estable_mejor = false;
        }
    }
    verificar(estable_mejor, "volando bajo, la estable es exacta y la del libro se equivoca 1,6 a 2,9 %");

    // -------------------------------------------------------------------------
    std::cout << "5. La normal inclinada (decision 42)" << std::endl;
    const glm::vec3 Z(0.0f, 0.0f, 1.0f);
    const glm::vec2 lejos(1500.0f, -2000.0f);   // un punto de la malla a 2500 u del ojo
    verificar(cerca(inclinar_normal(Z, lejos, R_real), vertical_local(lejos, R_real), 1.0e-5f)
                  && cerca(inclinar_normal(Z, lejos, R_exag), vertical_local(lejos, R_exag), 1.0e-5f),
              "la normal de un suelo horizontal, (0, 0, 1), pasa a ser la vertical local");
    const double inclinacion_real = glm::degrees(std::acos(vertical_local(glm::vec2(borde, 0.0f), R_real).z));
    const double inclinacion_exag = glm::degrees(std::acos(vertical_local(glm::vec2(borde, 0.0f), R_exag).z));
    verificar(cerca(inclinacion_real, 0.230, 0.01) && cerca(inclinacion_exag, 11.59, 0.01),
              "en el borde del clipmap se inclina 0,23 grados (real) y 11,6 (exagerada)");
    const glm::vec3 ladera = glm::normalize(glm::vec3(0.3f, -0.2f, 0.93f));   // una ladera cualquiera
    const glm::vec3 girada = inclinar_normal(ladera, lejos, R_exag);
    verificar(cerca(glm::length(girada), 1.0, 1.0e-5)
                  && cerca(glm::dot(girada, vertical_local(lejos, R_exag)), glm::dot(ladera, Z), 1.0e-5),
              "una ladera sigue unitaria y igual de inclinada, pero respecto de la vertical local");
    verificar(cerca(inclinar_normal(ladera, glm::vec2(0.0f), R_real), ladera, 1.0e-7f)
                  && cerca(inclinar_normal(ladera, lejos, 0.0f), ladera, 1.0e-7f),
              "debajo del ojo, o sin curvatura, la normal no cambia");

    // -------------------------------------------------------------------------
    std::cout << "6. La malla y el suelo continuado coinciden (decision 42)" << std::endl;
    // Un vértice de un terreno PLANO (a la altura del suelo) a la distancia
    // horizontal r del ojo, después de bajar caida(r). El ojo está a 5 km.
    // Con el radio exagerado, el horizonte queda a 3468 u en horizontal: la
    // ESQUINA del clipmap (3620 u) ya está DETRÁS de la curva. Ese vértice no
    // se ve: el rayo que va hacia él choca antes con la esfera (y en el
    // programa, la parte de la malla de adelante lo tapa con el z-buffer).
    bool en_la_esfera = true, rayo_coincide = true, normal_coincide = true;
    bool esquina_oculta = false;
    for (float R : {R_real, R_exag}) {
        const float horizonte_horizontal =
            R * std::sin(glm::radians(horizonte_depresion_grados(500.0f, R)));
        for (float r : {500.0f, 2560.0f, 3400.0f, 3620.0f}) {   // 2560: el borde; 3620: la esquina
            const glm::vec3 vertice(r, 0.0f, -caida(r, R));        // relativo al suelo debajo del ojo
            const glm::vec3 ojo(0.0f, 0.0f, 500.0f);
            // a) el vértice queda SOBRE la esfera (|vértice − centro| = R)
            const double z = static_cast<double>(vertice.z) + R;
            if (std::fabs(std::sqrt(static_cast<double>(r) * r + z * z) - R) > 1.0e-3) {
                en_la_esfera = false;
            }
            // b) el rayo del suelo continuado que mira hacia el vértice choca
            //    con la esfera justo ahí (no antes ni después), si el vértice
            //    está antes del horizonte; si está detrás, choca ANTES.
            const glm::vec3 hacia = vertice - ojo;
            const float     t     = distancia_al_suelo(glm::normalize(hacia), 500.0f, R);
            if (r < horizonte_horizontal) {
                if (std::fabs(t - glm::length(hacia)) > 0.01f) {
                    rayo_coincide = false;
                }
            } else if (t > 0.0f && t < glm::length(hacia) - 1.0f) {
                esquina_oculta = true;   // la esquina (exagerada) queda detrás de la curva
            }
            // c) la normal de ese vértice (plano: (0, 0, 1), inclinada) es la
            //    normal de la esfera en ese punto (del centro hacia el punto)
            const glm::vec3 normal_esfera = glm::normalize(glm::vec3(vertice.x, vertice.y, vertice.z + R));
            if (!cerca(inclinar_normal(Z, glm::vec2(r, 0.0f), R), normal_esfera, 1.0e-5f)) {
                normal_coincide = false;
            }
        }
    }
    verificar(en_la_esfera, "el vertice que baja caida(r) queda sobre la esfera (a menos de 1 mm)");
    verificar(rayo_coincide, "el rayo del suelo continuado hacia ese vertice la toca ahi mismo (menos de 1 cm)");
    verificar(esquina_oculta, "con la exagerada, la esquina del clipmap queda detras del horizonte (oculta)");
    verificar(normal_coincide, "y su normal inclinada es la de la esfera: misma luz en el borde de la malla");

    std::cout << (fallas == 0 ? "TODO OK" : "HAY FALLAS") << " (" << fallas << " fallas)" << std::endl;
    return fallas == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
