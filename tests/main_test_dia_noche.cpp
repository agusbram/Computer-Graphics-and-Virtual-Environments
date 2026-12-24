// -----------------------------------------------------------------------------
// main_test_dia_noche.cpp — prueba del CICLO DÍA/NOCHE (Práctico 09, opcional 2)
//
// Verifica por cálculo, sin dibujar nada (DiaNoche no usa OpenGL), el paso 1:
//   1. El RECORRIDO (decisión 26): con un sol pintado de prueba (el del
//      cubemap del profe: 29,8° de elevación), el sol sale a las 6:00 en el
//      horizonte del lado opuesto, pasa por el cenit a las 12:00, por el
//      pintado a las 16:00 y se pone a las 18:00 de su lado. El eje es
//      horizontal y la dirección, siempre unitaria y perpendicular al eje.
//   2. El RELOJ (decisión 25): detenido no avanza; normal = 3°/s (un día en
//      2 min); rápido = 12°/s (un día en 30 s); D los recorre en orden; O/P dan
//      la vuelta sin salirse de [0°, 360°); H vuelve al pintado.
//   3. El COLOR (decisión 27): la masa de aire vale 1 en el cenit y ~40 en el
//      horizonte; al mediodía el color es el de la decisión 18 (0,9); cuando el
//      sol baja, el azul cae más que el verde y el verde más que el rojo; y
//      debajo del horizonte el sol se apaga (suave entre +1° y -1°).
//   4. La hora como texto: "16:00", "00:00", "23:59".
// Y el paso 2:
//   5. La NOCHE (decisión 28): el brillo del cielo vale 1 de día y ~4 %
//      azulado de noche, y baja sin saltos en el medio; la luna está opuesta
//      al sol, es la luz directa de noche (~8 %, azulada) y el cambio de sol a
//      luna pasa con las dos luces en 0.
// Y el paso 3:
//   6. El CREPÚSCULO (decisiones 29 y 33): el peso de la mezcla vale 0 de día
//      y de noche, 0,8 (no 1) entre la puesta y -4°, sube y baja sin saltos,
//      y vale lo mismo al amanecer que al atardecer.
// Y el paso 4:
//   7. Las ESTRELLAS (decisiones 30 y 38): el peso vale 0 con el sol a -6° o
//      más arriba y 1 desde -12°, sube sin saltos; y el giro al revés del
//      cielo (giro_estrellas) deshace el del sol: a cualquier hora, el sol cae
//      en el MISMO punto del mapa de estrellas (no se mueve respecto de ellas).
//
// Compilar y correr (desde la raíz del proyecto; es UNA sola línea):
//   g++ -std=c++17 -Wall -Wextra -I./src src/sistemas/escena/DiaNoche.cpp tests/main_test_dia_noche.cpp -o build/test_dia_noche && ./build/test_dia_noche
// -----------------------------------------------------------------------------

#include <cmath>       // std::fabs: diferencias con tolerancia
#include <cstdlib>     // EXIT_SUCCESS, EXIT_FAILURE
#include <iostream>    // std::cout

#include <glm/glm.hpp> // glm::vec3, length, dot, normalize, radians, lessThanEqual, all

#include "sistemas/escena/DiaNoche.h"  // DiaNoche, LuzDirecta, masa_de_aire, transmitancia_aire, encendido_sol,
                             // hora_texto, brillo_cielo, encendido_luna, peso_crepusculo,
                             // peso_estrellas

static int fallas = 0;

static void verificar(bool ok, const char* texto)
{
    std::cout << (ok ? "  [OK]   " : "  [FALLA] ") << texto << std::endl;
    if (!ok) {
        ++fallas;
    }
}

static bool cerca(float a, float b, float tol)
{
    return std::fabs(a - b) <= tol;
}

static bool cerca(const glm::vec3& a, const glm::vec3& b, float tol)
{
    return glm::length(a - b) <= tol;
}

int main()
{
    // El sol pintado del cubemap del profe (lo informa el programa al
    // arrancar): (-0,7567, -0,4247, 0,4970), elevación 29,8°.
    const glm::vec3 pintado = glm::normalize(glm::vec3(-0.756714f, -0.424654f, 0.497045f));
    const glm::vec3 hacia_pintado = glm::normalize(glm::vec3(pintado.x, pintado.y, 0.0f));
    const glm::vec3 Z(0.0f, 0.0f, 1.0f);

    // -------------------------------------------------------------------------
    std::cout << "1. Recorrido (decision 26)" << std::endl;
    DiaNoche dia(pintado);
    verificar(cerca(dia.direccion_sol(), pintado, 1.0e-4f),
              "arranca en el sol pintado (la luz viene de donde se lo ve)");
    verificar(cerca(dia.elevacion_sol(), 29.8f, 0.05f), "elevacion al arrancar: 29,8 grados");
    verificar(hora_texto(dia.hora()) == "16:00", "hora al arrancar: 16:00");
    verificar(dia.reloj() == DiaNoche::Reloj::Detenido, "el reloj arranca detenido");
    verificar(cerca(dia.eje().z, 0.0f, 1.0e-6f) && cerca(glm::length(dia.eje()), 1.0f, 1.0e-5f),
              "el eje es horizontal y unitario");

    dia.mover(-dia.angulo());   // angulo 0 = la salida
    verificar(cerca(dia.direccion_sol(), -hacia_pintado, 1.0e-4f),
              "a las 6:00 sale en el horizonte, del lado opuesto al pintado");
    verificar(hora_texto(dia.hora()) == "06:00", "angulo 0 = 06:00");
    dia.mover(90.0f);
    verificar(cerca(dia.direccion_sol(), Z, 1.0e-4f), "a las 12:00 pasa por el cenit");
    verificar(hora_texto(dia.hora()) == "12:00", "angulo 90 = 12:00");
    dia.mover(90.0f);
    verificar(cerca(dia.direccion_sol(), hacia_pintado, 1.0e-4f),
              "a las 18:00 se pone en el horizonte, del lado del pintado");
    dia.mover(90.0f);
    verificar(cerca(dia.direccion_sol(), -Z, 1.0e-4f), "a las 0:00 esta debajo, en el nadir");
    verificar(hora_texto(dia.hora()) == "00:00", "angulo 270 = 00:00");

    bool unitaria = true, perpendicular = true;
    for (int i = 0; i < 72; ++i) {   // una vuelta entera, de a 5 grados
        dia.mover(5.0f);
        unitaria      = unitaria && cerca(glm::length(dia.direccion_sol()), 1.0f, 1.0e-5f);
        perpendicular = perpendicular && cerca(glm::dot(dia.direccion_sol(), dia.eje()), 0.0f, 1.0e-5f);
    }
    verificar(unitaria, "la direccion es unitaria a cualquier hora");
    verificar(perpendicular, "la direccion es perpendicular al eje (gira alrededor de el)");

    // -------------------------------------------------------------------------
    std::cout << "2. Reloj (decision 25)" << std::endl;
    DiaNoche reloj(pintado);
    const float a0 = reloj.angulo();
    reloj.avanzar(10.0f);
    verificar(cerca(reloj.angulo(), a0, 1.0e-5f), "detenido: 10 s no mueven el sol");
    verificar(reloj.cambiar_reloj() == DiaNoche::Reloj::Normal, "D: detenido -> normal");
    reloj.avanzar(10.0f);
    verificar(cerca(reloj.angulo(), a0 + 30.0f, 1.0e-3f), "normal: 10 s = 30 grados (un dia en 2 min)");
    verificar(reloj.cambiar_reloj() == DiaNoche::Reloj::Rapido, "D: normal -> rapido");
    reloj.avanzar(1.0f);
    verificar(cerca(reloj.angulo(), a0 + 42.0f, 1.0e-3f), "rapido: 1 s = 12 grados (un dia en 30 s)");
    verificar(reloj.cambiar_reloj() == DiaNoche::Reloj::Detenido, "D: rapido -> detenido");
    reloj.mover(-400.0f);
    verificar(reloj.angulo() >= 0.0f && reloj.angulo() < 360.0f, "O: atrasar 400 grados da la vuelta");
    reloj.mover(1000.0f);
    verificar(reloj.angulo() >= 0.0f && reloj.angulo() < 360.0f, "P: adelantar 1000 grados da la vuelta");
    reloj.volver_al_pintado();
    verificar(cerca(reloj.direccion_sol(), pintado, 1.0e-4f), "H: vuelve al sol pintado");

    // -------------------------------------------------------------------------
    std::cout << "3. Color (decision 27)" << std::endl;
    verificar(cerca(masa_de_aire(90.0f), 1.0f, 1.0e-4f), "masa de aire en el cenit: 1");
    verificar(cerca(masa_de_aire(0.0f), 39.9f, 0.1f), "masa de aire en el horizonte: ~40 (no infinito)");
    verificar(masa_de_aire(60.0f) < masa_de_aire(30.0f) && masa_de_aire(30.0f) < masa_de_aire(10.0f)
                  && masa_de_aire(10.0f) < masa_de_aire(0.0f),
              "cuanto mas bajo el sol, mas aire");
    // Con una Tierra plana sería 1/sen(e): a 30° da 2. Lejos del horizonte la
    // curvatura casi no cambia nada.
    verificar(cerca(masa_de_aire(30.0f), 2.0f, 0.01f), "a 30 grados, casi 1/sen(e) = 2 (Tierra plana)");

    const glm::vec3 mediodia(0.9f);
    DiaNoche color(pintado);
    color.mover(90.0f - color.angulo());   // las 12:00
    verificar(cerca(color.color_sol(mediodia), mediodia, 1.0e-4f), "al mediodia, el color de la decision 18 (0,9)");
    const glm::vec3 t10 = transmitancia_aire(10.0f);
    verificar(cerca(t10, glm::vec3(0.826f, 0.637f, 0.358f), 0.01f), "a 10 grados llega (0,83 0,64 0,36)");
    verificar(t10.b < t10.g && t10.g < t10.r, "el azul cae mas que el verde y el verde mas que el rojo");
    const glm::vec3 t2 = transmitancia_aire(2.0f);
    verificar(t2.g / t2.r < t10.g / t10.r && t2.b / t2.r < t10.b / t10.r,
              "mas bajo, mas rojo (2 grados contra 10)");
    verificar(cerca(encendido_sol(1.0f), 1.0f, 1.0e-6f) && cerca(encendido_sol(-1.0f), 0.0f, 1.0e-6f)
                  && cerca(encendido_sol(0.0f), 0.5f, 1.0e-6f),
              "encendido: 1 a +1 grado, 0,5 en el horizonte, 0 a -1 grado");
    color.mover(95.0f);   // 12:00 + 95° = 18:20, sol a -5°
    verificar(cerca(color.elevacion_sol(), -5.0f, 0.01f) && color.color_sol(mediodia) == glm::vec3(0.0f),
              "a las 18:20 (sol a -5 grados) esta apagado");

    // -------------------------------------------------------------------------
    std::cout << "4. La hora como texto" << std::endl;
    verificar(hora_texto(16.0130f) == "16:00", "16,013 h -> 16:00 (no redondea para arriba)");
    verificar(hora_texto(23.9999f) == "23:59", "23,9999 h -> 23:59 (nunca 24:00)");
    verificar(hora_texto(0.5f) == "00:30", "0,5 h -> 00:30");

    // -------------------------------------------------------------------------
    std::cout << "5. La noche (decision 28)" << std::endl;
    verificar(brillo_cielo(6.0f) == glm::vec3(1.0f) && brillo_cielo(45.0f) == glm::vec3(1.0f),
              "de dia (sol a 6 grados o mas) el cielo esta entero");
    const glm::vec3 piso = brillo_cielo(-12.0f);
    verificar(brillo_cielo(-40.0f) == piso && brillo_cielo(-90.0f) == piso,
              "desde -12 grados, el minimo (noche cerrada)");
    const float media_piso = (piso.r + piso.g + piso.b) / 3.0f;
    verificar(media_piso > 0.03f && media_piso < 0.05f && piso.r < piso.g && piso.g < piso.b,
              "el minimo es ~4 % y azulado (mas azul que verde, mas verde que rojo)");
    verificar(cerca(brillo_cielo(0.0f).g, 0.75f, 0.01f), "en la puesta (0 grados) queda ~75 %");
    bool baja_sin_saltos = true;
    glm::vec3 anterior = brillo_cielo(8.0f);
    for (float e = 7.9f; e > -14.0f; e -= 0.1f) {
        const glm::vec3 b = brillo_cielo(e);
        // nunca aclara al bajar el sol, y entre 0,1 grado y el siguiente cambia poco
        baja_sin_saltos = baja_sin_saltos && glm::all(glm::lessThanEqual(b, anterior))
                          && glm::length(anterior - b) < 0.02f;
        anterior = b;
    }
    verificar(baja_sin_saltos, "al bajar el sol, el cielo se oscurece sin saltos y sin volver a aclarar");

    DiaNoche noche(pintado);
    verificar(!noche.luz_de_luna() && noche.luz_directa(mediodia).color == noche.color_sol(mediodia)
                  && noche.luz_directa(mediodia).direccion == noche.direccion_sol(),
              "a las 16:00 la luz directa es el sol");
    verificar(cerca(noche.direccion_luna(), -noche.direccion_sol(), 1.0e-6f)
                  && cerca(noche.elevacion_luna(), -noche.elevacion_sol(), 1.0e-4f),
              "la luna llena esta del lado opuesto al sol");
    noche.mover(270.0f - noche.angulo());   // medianoche: el sol en el nadir
    const LuzDirecta medianoche = noche.luz_directa(mediodia);
    verificar(medianoche.es_luna && cerca(medianoche.direccion, Z, 1.0e-4f),
              "a medianoche la luz directa es la luna, en el cenit");
    const glm::vec3 relativa = medianoche.color / mediodia;   // la luna sobre el sol de mediodia
    const float media_luna = (relativa.r + relativa.g + relativa.b) / 3.0f;
    verificar(media_luna > 0.07f && media_luna < 0.09f && relativa.r < relativa.g && relativa.g < relativa.b,
              "la luna en el cenit: ~8 % del sol de mediodia, azulada");

    // El cambio de sol a luna: del lado del pintado, despues de las 18:00, una
    // elevacion -x se alcanza a 180 + x grados.
    noche.mover(180.9f - noche.angulo());   // sol a -0,9 grados: todavia es el sol
    const LuzDirecta antes = noche.luz_directa(mediodia);
    noche.mover(181.1f - noche.angulo());   // sol a -1,1 grados: ya es la luna
    const LuzDirecta despues = noche.luz_directa(mediodia);
    verificar(!antes.es_luna && despues.es_luna, "el cambio de sol a luna es con el sol a -1 grado");
    verificar(glm::length(antes.color) < 0.002f && glm::length(despues.color) < 0.002f,
              "en el cambio las dos luces valen casi 0 (no se nota el salto de direccion)");
    noche.mover(183.5f - noche.angulo());   // sol a -3,5 grados: luna entera, a +3,5 grados
    const LuzDirecta saliendo = noche.luz_directa(mediodia);
    verificar(saliendo.es_luna && saliendo.color.r > saliendo.color.b,
              "la luna recien salida es rojiza (cruza mucho aire, como el sol)");
    verificar(cerca(encendido_luna(-1.0f), 0.0f, 1.0e-6f) && cerca(encendido_luna(-3.0f), 1.0f, 1.0e-6f)
                  && cerca(encendido_luna(-2.0f), 0.5f, 1.0e-6f) && cerca(encendido_luna(5.0f), 0.0f, 1.0e-6f),
              "encendido de la luna: 0 con el sol a -1 grado, 0,5 a -2, 1 a -3");

    // --- 6. El crepusculo (paso 3, decisiones 29 y 33) ------------------------
    std::cout << "6. El crepusculo (decisiones 29 y 33)" << std::endl;
    verificar(peso_crepusculo(10.0f) == 0.0f && peso_crepusculo(45.0f) == 0.0f
                  && peso_crepusculo(90.0f) == 0.0f,
              "de dia (sol a 10 grados o mas) el cielo no se tine");
    verificar(peso_crepusculo(-12.0f) == 0.0f && peso_crepusculo(-40.0f) == 0.0f
                  && peso_crepusculo(-90.0f) == 0.0f,
              "de noche (sol a -12 grados o menos) tampoco");
    verificar(cerca(peso_crepusculo(0.0f), 0.8f, 1.0e-6f) && cerca(peso_crepusculo(-2.0f), 0.8f, 1.0e-6f)
                  && cerca(peso_crepusculo(-4.0f), 0.8f, 1.0e-6f),
              "entre la puesta (0) y -4 grados, el maximo: 0,8 (decision 33: no tapa del todo)");
    verificar(cerca(peso_crepusculo(5.0f), 0.4f, 1.0e-6f) && cerca(peso_crepusculo(-8.0f), 0.4f, 1.0e-6f),
              "a mitad de la subida (5 grados) y de la bajada (-8 grados), 0,4");
    // Sin saltos ni dientes: de 12 a 0 grados no baja nunca, de -4 a -14 no
    // sube nunca, y entre dos elevaciones a 0,1 grado nunca cambia mas de 0,02.
    // (La pendiente maxima de smoothstep es 1,5 / ancho del tramo: en la
    // bajada, de 8 grados, 1,5 / 8 x 0,8 = 0,15 por grado = 0,015 cada 0,1.
    // Un salto, en cambio, seria de hasta 0,8 de golpe.)
    bool sube_suave = true;
    for (float e = 12.0f; e >= -14.0f; e -= 0.1f) {
        const float antes_p   = peso_crepusculo(e + 0.1f);
        const float ahora_p   = peso_crepusculo(e);
        const bool  en_subida = (e >= 0.0f);
        const bool  en_bajada = (e <= -4.0f);
        if (std::fabs(ahora_p - antes_p) > 0.02f
            || (en_subida && ahora_p < antes_p - 1.0e-6f)
            || (en_bajada && ahora_p > antes_p + 1.0e-6f)) {
            sube_suave = false;
        }
    }
    verificar(sube_suave, "el peso sube y baja sin saltos (curvas en S)");
    // Al amanecer y al atardecer, la misma elevacion da el mismo tinte: por
    // ejemplo, el sol a 3 grados a las 6:12 (angulo 3) y a las 17:48 (177).
    DiaNoche crep(pintado);
    crep.mover(3.0f - crep.angulo());
    const float manana = crep.peso_crepusculo();
    crep.mover(177.0f - crep.angulo());
    const float tarde = crep.peso_crepusculo();
    verificar(manana > 0.0f && cerca(manana, tarde, 1.0e-4f)
                  && cerca(tarde, peso_crepusculo(crep.elevacion_sol()), 1.0e-6f),
              "con el sol a 3 grados, el mismo tinte al amanecer que al atardecer");

    // --- 7. Las estrellas (paso 4, decisiones 30 y 38) ------------------------
    std::cout << "7. Las estrellas (decisiones 30 y 38)" << std::endl;
    verificar(peso_estrellas(-6.0f) == 0.0f && peso_estrellas(0.0f) == 0.0f
                  && peso_estrellas(45.0f) == 0.0f && peso_estrellas(90.0f) == 0.0f,
              "de dia y en el crepusculo civil (sol a -6 grados o mas) no hay estrellas");
    verificar(cerca(peso_estrellas(-12.0f), 1.0f, 1.0e-6f) && cerca(peso_estrellas(-40.0f), 1.0f, 1.0e-6f)
                  && cerca(peso_estrellas(-90.0f), 1.0f, 1.0e-6f),
              "de noche cerrada (sol a -12 grados o menos) se ven todas: 1");
    verificar(cerca(peso_estrellas(-9.0f), 0.5f, 1.0e-6f),
              "a mitad del camino (-9 grados), 0,5");
    // Sin saltos: de -5 a -13 grados no baja nunca y entre dos elevaciones a
    // 0,1 grado nunca cambia mas de 0,03 (pendiente maxima de smoothstep:
    // 1,5 / 6 grados = 0,25 por grado = 0,025 cada 0,1).
    bool estrellas_suave = true;
    for (float e = -5.0f; e >= -13.0f; e -= 0.1f) {
        const float antes_p = peso_estrellas(e + 0.1f);
        const float ahora_p = peso_estrellas(e);
        if (std::fabs(ahora_p - antes_p) > 0.03f || ahora_p < antes_p - 1.0e-6f) {
            estrellas_suave = false;
        }
    }
    verificar(estrellas_suave, "aparecen sin saltos (curva en S) y no vuelven a apagarse al bajar el sol");
    // Giran CON el sol (decision 30): giro_estrellas() deshace el giro del sol,
    // asi que llevar la direccion del sol al mapa de estrellas da SIEMPRE el
    // mismo punto (el de las 6:00, la salida). Se prueba a varias horas.
    DiaNoche cielo(pintado);
    cielo.mover(0.0f - cielo.angulo());   // 6:00: sin girar
    const glm::vec3 sol_en_mapa = cielo.giro_estrellas() * cielo.direccion_sol();
    bool sol_quieto = true;
    for (float a = 0.0f; a < 360.0f; a += 37.0f) {   // 37: horas "desparejas", no solo las redondas
        cielo.mover(a - cielo.angulo());
        if (!cerca(cielo.giro_estrellas() * cielo.direccion_sol(), sol_en_mapa, 1.0e-5f)) {
            sol_quieto = false;
        }
    }
    verificar(sol_quieto, "el sol cae siempre en el mismo punto del mapa de estrellas (giran juntos)");
    // giro_estrellas() es la INVERSA de rotacion(): las dos seguidas no giran nada.
    cielo.mover(130.0f - cielo.angulo());
    const glm::mat3 ida_y_vuelta = cielo.rotacion() * cielo.giro_estrellas();
    verificar(cerca(ida_y_vuelta[0], glm::vec3(1, 0, 0), 1.0e-5f)
                  && cerca(ida_y_vuelta[1], glm::vec3(0, 1, 0), 1.0e-5f)
                  && cerca(ida_y_vuelta[2], glm::vec3(0, 0, 1), 1.0e-5f),
              "giro_estrellas es la inversa de rotacion (las dos seguidas = identidad)");

    std::cout << (fallas == 0 ? "TODO OK" : "HAY FALLAS") << " (" << fallas << " fallas)" << std::endl;
    return fallas == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
