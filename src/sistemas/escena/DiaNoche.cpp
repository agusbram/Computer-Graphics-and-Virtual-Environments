// -----------------------------------------------------------------------------
// DiaNoche.cpp — el reloj del ciclo día/noche y el color del sol
//                (Práctico 09, opcional 2; ver DiaNoche.h)
// -----------------------------------------------------------------------------

#include "sistemas/escena/DiaNoche.h"  // la declaración que se implementa acá

#include <cmath>             // std::fmod, std::floor, std::sqrt, std::sin, std::asin
#include <cstdio>            // std::snprintf: la hora como texto

#include <glm/gtc/matrix_transform.hpp>   // glm::rotate: el giro del sol alrededor del eje

namespace {

// --- Decisión 25: las velocidades del reloj -----------------------------------
// Un día completo (360°) en 2 min (normal) o en 30 s (rápido): 3°/s y 12°/s.
// Con la normal, el sol tarda ~10 s en ir desde la hora del pintado (29,8°)
// hasta el horizonte, y el día (de las 6:00 a las 18:00) dura 1 minuto.
constexpr float kSegundosPorDiaNormal = 120.0f;
constexpr float kSegundosPorDiaRapido = 30.0f;

// --- Decisión 27: el aire -----------------------------------------------------
// τ = ESPESOR ÓPTICO del aire mirando al cenit desde el nivel del mar: de la luz
// del sol llega la fracción e^(-τ). Es la misma ley de la niebla de la Parte 4,
// 1 - f = e^(-d/V): lo que atraviesa un medio cae exponencialmente con lo que
// atraviesa (ley de Beer-Lambert). La diferencia: la niebla trata igual a los
// tres canales y el aire no.
// Las moléculas del aire son mucho más chicas que la longitud de onda λ de la
// luz, y entonces la desvían como 1/λ⁴ (dispersión de RAYLEIGH): el azul
// (450 nm) se desvía ~5 veces más que el rojo (680 nm). La luz azul desviada es
// la que pinta el cielo; la que sigue derecho, la del sol, va quedando roja
// cuanto más aire cruza. Valores aproximados para λ = 680 nm (R), 550 nm (G) y
// 450 nm (B); no incluyen el polvo ni la humedad, que la atenúan más.
const glm::vec3 kTauRayleigh(0.0411f, 0.0974f, 0.2213f);

// Para el CAMINO por el aire: la Tierra es una esfera de radio R = 6371 km y el
// aire, una capa de espesor H = 8 km. (Es la "atmósfera homogénea": todo el
// aire, apretado a la densidad que tiene en el suelo, ocuparía unos 8 km.)
// En la cuenta solo importa el cociente R/H.
constexpr float kRsobreH = 6371.0f / 8.0f;

// --- Decisión 28: la noche (paso 2) -------------------------------------------
// EL CIELO se oscurece entre dos elevaciones del SOL:
//   +6°  : desde acá para arriba, cielo de día (brillo 1). Por debajo empieza
//          la "hora dorada": el sol ya alumbra poco al cielo y este se apaga.
//   -12° : desde acá para abajo, noche cerrada (el mínimo). Es el fin del
//          crepúsculo NÁUTICO (con el sol a -6° termina el civil y a -18° el
//          astronómico): a -12° el cielo ya está casi negro y se ven las
//          estrellas (paso 4).
// Entre las dos, una curva en S (smoothstep), como el apagado del sol: sin
// quiebres. Queda 0,75 en la puesta (0°) y ~0,29 a -6°.
constexpr float kCieloDia   = 6.0f;
constexpr float kCieloNoche = -12.0f;

// El MÍNIMO de la noche: ~4 % de la luz del cielo de día, más en el azul. Es
// lineal (multiplica a la luz). ¿Por qué azulado? De noche el ojo ve con los
// BASTONES, que son más sensibles al azul verdoso que al rojo (efecto
// Purkinje): la noche de luna se percibe azulada. Por eso el cine filma "noche
// americana" (de día, con un filtro azul y subexpuesto). Ejemplo: el azul del
// degradé arriba, (0,22 0,42 0,78) en sRGB, queda (0,04 0,10 0,22): un azul
// marino oscuro (las cuentas, en lineal: se pasa a lineal, se multiplica y se
// vuelve a sRGB).
const glm::vec3 kPisoCielo(0.030f, 0.040f, 0.060f);

// LA LUNA LLENA, relativa al sol de MEDIODÍA, por canal: ~8 %, azulada (por lo
// mismo que el cielo). La de verdad es unas 400 000 veces más débil que el sol,
// pero el ojo se acostumbra a la oscuridad (y una cámara expone más tiempo); la
// pantalla no puede mostrar ese rango, así que se elige un valor con el que de
// noche se vea el relieve (es lo mismo que pasó con el disco del sol, que se
// dibuja más grande que el real porque la pantalla no encandila).
const glm::vec3 kLunaLlena(0.065f, 0.075f, 0.095f);

// La luna se enciende cuando el sol terminó de apagarse: con el sol a -1° la
// luz del sol ya es 0 (encendido_sol) y desde ahí sube la de la luna, hasta
// estar entera con el sol a -3°. Con UNA sola luz direccional no pueden estar
// las dos encendidas a la vez (son direcciones opuestas): así nunca se
// superponen y el cambio de dirección pasa cuando las dos valen 0.
constexpr float kLunaEmpieza = -1.0f;
constexpr float kLunaEntera  = -3.0f;

// --- Decisiones 29 y 33: el crepúsculo (paso 3) -------------------------------
// CUÁNDO se tiñe el cielo, según la elevación del SOL (grados). El peso sube,
// se queda arriba un rato y baja, con dos curvas en S (smoothstep):
//   +10° -> 0°  : SUBE. Es la "hora dorada": la luz del sol ya cruza mucho aire
//                 y llega anaranjada (a 10° la transmitancia es (0,74 0,57
//                 0,32)), y el cielo bajo empieza a tomar ese color.
//    0° -> -4°  : PLENO. Lo más colorido del crepúsculo es JUSTO DESPUÉS de la
//                 puesta: el sol ya no se ve, pero todavía ilumina desde abajo
//                 el aire alto, y eso es lo que se ve naranja y rosado.
//   -4° -> -12° : BAJA, hasta la noche cerrada (kCieloNoche: la misma
//                 elevación en la que brillo_cielo llega a su mínimo). En ese
//                 tramo, además, el brillo del cielo ya oscureció casi todo:
//                 el tinte se apaga junto con el cielo (es la "hora azul").
constexpr float kCrepEmpieza    = 10.0f;    // grados: arriba de esto, sin tinte
constexpr float kCrepPleno      = 0.0f;     // grados: desde la puesta, el tinte entero...
constexpr float kCrepPlenoHasta = -4.0f;    // grados: ...hasta acá

// CUÁNTO tapa el degradé del crepúsculo, como máximo (decisión 33): 80 %. Con
// el 100 %, en la puesta el degradé (liso) taparía del todo al cubemap y sus
// nubes desaparecerían un rato; con el 80 % se siguen viendo, teñidas.
constexpr float kCrepMaximo = 0.8f;

// --- Decisión 38: las estrellas (paso 4) ---------------------------------------
// CUÁNDO aparecen, según la elevación del SOL (grados). En la realidad el
// crepúsculo se divide en tres tramos, según cuánto bajó el sol:
//   civil (0° a -6°), náutico (-6° a -12°) y astronómico (-12° a -18°).
// Las estrellas más brillantes se empiezan a ver al terminar el CIVIL (-6°) y
// todas recién al terminar el astronómico (-18°). En esta escena la noche
// cerrada es -12° (kCieloNoche: ahí el cielo llega a su mínimo), así que las
// estrellas aparecen en el tramo NÁUTICO, con una curva en S:
//   -6°  : todavía 0 (el cielo está claro y el crepúsculo, a medio apagar);
//   -9°  : 0,5;
//   -12° : 1, todas, con el cielo ya en su mínimo.
// El brillo de CADA estrella (unas más, otras menos) es del shader (decisión
// 36): esto es solo cuánto se ve el conjunto según la hora.
constexpr float kEstrellasEmpiezan = -6.0f;   // grados: arriba de esto, sin estrellas
                                              // (terminan en kCieloNoche, -12°: todas)

} // namespace

// =============================================================================
// El color del sol
// =============================================================================

float masa_de_aire(float elevacion_grados)
{
    // Un rayo sale del suelo, a distancia R del centro de la Tierra, hacia el
    // sol (dirección d unitaria, con elevación e), y se busca dónde cruza el
    // borde de la capa de aire (radio R + H). Es una intersección rayo-esfera:
    //   |p + t·d|² = (R + H)²,  con |p| = R y p·d = R·sen e
    //   t² + 2·t·R·sen e - (2·R·H + H²) = 0
    //   t = -R·sen e + √(R²·sen²e + 2·R·H + H²)      (la raíz positiva)
    // Dividido por H (el camino con el sol en el cenit) y con k = R/H:
    //   masa = √(k²·sen²e + 2k + 1) - k·sen e
    // En el cenit (sen e = 1) da √((k + 1)²) - k = 1; en el horizonte,
    // √(2k + 1) ≈ 40. Con una Tierra PLANA sería 1/sen e, que en el horizonte
    // se va a infinito: la curvatura es lo que la deja en ~40.
    const float k = kRsobreH;
    const float s = std::sin(glm::radians(elevacion_grados));
    return std::sqrt(k * k * s * s + 2.0f * k + 1.0f) - k * s;
}

glm::vec3 transmitancia_aire(float elevacion_grados)
{
    // Llega e^(-τ·masa). Dividido por lo que llega al mediodía, e^(-τ), queda
    // e^(-τ·(masa - 1)): 1 en el cenit. Así el sol de mediodía es justo el de
    // la decisión 18 (0,9) y el aire solo lo cambia cuando el sol baja.
    // Ejemplos con 0,9 al mediodía (R, G, B):
    //   60° -> (0,89 0,89 0,87)    29,8° (pintado) -> (0,86 0,82 0,72)
    //   10° -> (0,74 0,57 0,32)     5° -> (0,61 0,35 0,11)
    //    2° -> (0,40 0,13 0,01)     0° -> (0,19 0,02 0,00)
    // glm::exp de un vec3 calcula la exponencial de cada canal por separado.
    const float m = masa_de_aire(elevacion_grados);
    return glm::exp(-kTauRayleigh * (m - 1.0f));
}

float encendido_sol(float elevacion_grados)
{
    // El disco del sol (el del halo) mide 2°, radio 1°: con el centro a +1°
    // toca el horizonte con el borde de abajo; con el centro a -1°, se hundió
    // entero. En ese tramo la luz baja con smoothstep (la misma curva en S de
    // la niebla del cielo, Parte 4), sin quiebres. Sin esto se apagaría de
    // golpe al cruzar 0°: un salto de luz en toda la escena.
    return glm::smoothstep(-1.0f, 1.0f, elevacion_grados);
}

// =============================================================================
// La noche (paso 2, decisión 28)
// =============================================================================

glm::vec3 brillo_cielo(float elevacion_sol_grados)
{
    // t: 0 de noche (sol a -12° o más abajo), 1 de día (a 6° o más arriba), con
    // una S en el medio. Después se lleva [0, 1] a [kPisoCielo, 1] con mix:
    // mix(a, b, t) = a + (b - a)·t, por canal. Así el mínimo no es negro: de
    // noche queda un poco de cielo (el de la luna y las estrellas).
    const float t = glm::smoothstep(kCieloNoche, kCieloDia, elevacion_sol_grados);
    return glm::mix(kPisoCielo, glm::vec3(1.0f), t);
}

float encendido_luna(float elevacion_sol_grados)
{
    // smoothstep(a, b, x) con a > b también vale: da 0 en x = a y 1 en x = b.
    // Acá: 0 con el sol a -1° (y más arriba), 1 con el sol a -3° (y más abajo).
    return glm::smoothstep(kLunaEmpieza, kLunaEntera, elevacion_sol_grados);
}

// =============================================================================
// El crepúsculo (paso 3, decisiones 29 y 33)
// =============================================================================

float peso_crepusculo(float elevacion_sol_grados)
{
    // Dos curvas en S que se multiplican:
    //   sube: 0 con el sol a 10°, 1 en la puesta (0°) y más abajo.
    //         (smoothstep con los bordes al revés, como en encendido_luna.)
    //   baja: 1 con el sol a -4° y más arriba, 0 a -12° y más abajo.
    // El producto vale 1 solo donde las dos valen 1 (entre 0° y -4°) y 0 si
    // alguna vale 0 (de día o de noche). Ejemplos (con el máximo de 0,8):
    //   10° -> 0     5° -> 0,4     0° a -4° -> 0,8     -8° -> 0,4     -12° -> 0
    const float sube = glm::smoothstep(kCrepEmpieza, kCrepPleno, elevacion_sol_grados);
    const float baja = glm::smoothstep(kCieloNoche, kCrepPlenoHasta, elevacion_sol_grados);
    return kCrepMaximo * sube * baja;
}

// =============================================================================
// Las estrellas (paso 4, decisión 38)
// =============================================================================

float peso_estrellas(float elevacion_sol_grados)
{
    // Una sola curva en S, con los bordes al revés (como encendido_luna):
    // 0 con el sol a -6° y más arriba, 1 con el sol a -12° y más abajo.
    // Ejemplos:  -6° -> 0     -7,5° -> 0,16     -9° -> 0,5     -12° -> 1
    // Comparado con el crepúsculo: a -8° el tinte está en 0,4 (se va) y las
    // estrellas en 0,26 (llegan). Se cruzan sin pisarse.
    return glm::smoothstep(kEstrellasEmpiezan, kCieloNoche, elevacion_sol_grados);
}

std::string hora_texto(float hora)
{
    // Minutos enteros desde la medianoche. Con floor y no redondeo: 16:00,8 se
    // muestra "16:00" y 23:59,9 nunca llega a mostrarse "24:00".
    const int minutos = static_cast<int>(std::floor(hora * 60.0f)) % (24 * 60);
    char texto[32];   // sobra lugar: "hh:mm" son 5 caracteres + el '\0'
    std::snprintf(texto, sizeof texto, "%02d:%02d", minutos / 60, minutos % 60);
    return texto;
}

// =============================================================================
// El recorrido y el reloj (decisiones 25 y 26)
// =============================================================================

DiaNoche::DiaNoche(const glm::vec3& dir_sol_pintado)
{
    // La parte HORIZONTAL de la dirección del pintado (su "sombra" sobre el
    // plano X-Y), normalizada: hacia ese lado se pone el sol. Si el pintado
    // estuviera justo en el cenit no tendría sombra; entonces sirve cualquier
    // lado (+X).
    glm::vec3 hacia_pintado(dir_sol_pintado.x, dir_sol_pintado.y, 0.0f);
    if (glm::length(hacia_pintado) < 1.0e-4f) {
        hacia_pintado = glm::vec3(1.0f, 0.0f, 0.0f);
    }
    hacia_pintado = glm::normalize(hacia_pintado);

    // A las 6:00 el sol está en el horizonte, del lado OPUESTO al pintado.
    salida_ = -hacia_pintado;

    // El EJE de giro: horizontal y perpendicular al plano vertical en el que
    // está el pintado (el mismo plano que recorrían O/P en la Parte 2). Con
    // eje = salida × Z, la regla de la mano derecha lleva la salida hacia
    // arriba: eje × salida = Z (es la propiedad (a × b) × a = b para a y b
    // unitarios y perpendiculares). Así, girando 90°, el sol llega al cenit.
    eje_ = glm::cross(salida_, glm::vec3(0.0f, 0.0f, 1.0f));

    // A qué hora pasa por el pintado: de 0° a 90° el sol sube por el lado de
    // la salida; de 90° a 180° baja por el lado del pintado, y una elevación e
    // de ese lado se alcanza a 180° - e. Con el pintado a 29,8°: 150,2° ->
    // 6 h + 150,2° / 15°/h = 16:00 (y 48 s).
    const float e_pintado = glm::degrees(std::asin(glm::clamp(dir_sol_pintado.z, -1.0f, 1.0f)));
    angulo_pintado_ = 180.0f - e_pintado;
    angulo_         = angulo_pintado_;
}

void DiaNoche::avanzar(float dt)
{
    // Grados por segundo según la velocidad (360° = un día). Detenido: 0.
    float grados_por_segundo = 0.0f;
    if (reloj_ == Reloj::Normal) {
        grados_por_segundo = 360.0f / kSegundosPorDiaNormal;
    } else if (reloj_ == Reloj::Rapido) {
        grados_por_segundo = 360.0f / kSegundosPorDiaRapido;
    }
    mover(grados_por_segundo * dt);
}

DiaNoche::Reloj DiaNoche::cambiar_reloj()
{
    switch (reloj_) {
        case Reloj::Detenido: reloj_ = Reloj::Normal;   break;
        case Reloj::Normal:   reloj_ = Reloj::Rapido;   break;
        case Reloj::Rapido:   reloj_ = Reloj::Detenido; break;
    }
    return reloj_;
}

void DiaNoche::mover(float grados)
{
    // fmod deja el resto con el signo del dividendo (fmod(-5, 360) = -5): si
    // quedó negativo se le suma una vuelta. El segundo if cubre un caso de
    // redondeo: -0,00001 + 360 en float da exactamente 360.
    angulo_ = std::fmod(angulo_ + grados, 360.0f);
    if (angulo_ < 0.0f) {
        angulo_ += 360.0f;
    }
    if (angulo_ >= 360.0f) {
        angulo_ -= 360.0f;
    }
}

void DiaNoche::volver_al_pintado()
{
    angulo_ = angulo_pintado_;
}

float DiaNoche::hora() const
{
    // 0° son las 6:00 y van 15° por hora; fmod da la vuelta a las 24 h (270°
    // son 6 + 18 = 24 -> las 0:00).
    return std::fmod(6.0f + angulo_ / 15.0f, 24.0f);
}

float DiaNoche::hora_pintado() const
{
    return std::fmod(6.0f + angulo_pintado_ / 15.0f, 24.0f);
}

glm::mat3 DiaNoche::rotacion() const
{
    // La guía: el sol GIRA alrededor de un eje horizontal. glm::rotate arma la
    // matriz de ese giro (fórmula de Rodrigues): angulo_ grados alrededor de
    // eje_, con la regla de la mano derecha. Devuelve una mat4 (sirve para
    // puntos); para una DIRECCIÓN alcanza la parte 3x3, sin traslación.
    return glm::mat3(glm::rotate(glm::mat4(1.0f), glm::radians(angulo_), eje_));
}

glm::mat3 DiaNoche::giro_estrellas() const
{
    // LAS ESTRELLAS GIRAN CON EL SOL (decisión 30). La idea: hay un "mapa de
    // estrellas" FIJO, que es el cielo tal como está a las 6:00 (ángulo 0,
    // sin girar). A otra hora, todo ese cielo giró rotacion(), igual que el
    // sol: una estrella que en el mapa está en la dirección s, ahora se ve en
    //     d = rotacion() · s.
    // fondo.fs hace la pregunta AL REVÉS: "este píxel mira en la dirección d;
    // ¿qué parte del mapa cae ahí?". Hay que deshacer el giro:
    //     s = rotacion()⁻¹ · d.
    // La inversa de una ROTACIÓN es su TRASPUESTA (sus columnas son unitarias
    // y perpendiculares entre sí): más barata y exacta que glm::inverse.
    // Ejemplo: al mediodía (90°) el sol está en el cenit; giro_estrellas() ·
    // (0, 0, 1) da `salida_`, que es donde está el sol en el mapa (siempre en
    // el mismo lugar: el sol no se mueve respecto de las estrellas, decisión 30).
    // Se calcula acá, en la CPU, una vez por cuadro: el shader recibe la matriz
    // lista y no hace la traspuesta en cada píxel.
    return glm::transpose(rotacion());
}

glm::vec3 DiaNoche::direccion_sol() const
{
    // La dirección de la salida, girada lo que avanzó la hora. Queda unitaria
    // (un giro no cambia largos) y siempre perpendicular al eje: el sol recorre
    // un círculo máximo que pasa por la salida, el cenit y el sol pintado.
    // Equivale a -cos(a)·hacia_pintado + sen(a)·Z, con a = angulo_.
    return rotacion() * salida_;
}

float DiaNoche::elevacion_sol() const
{
    // Con Z arriba, la componente z de una dirección unitaria es el SENO de su
    // elevación (como en Skybox::elevacion_sol_grados).
    return glm::degrees(std::asin(glm::clamp(direccion_sol().z, -1.0f, 1.0f)));
}

glm::vec3 DiaNoche::color_sol(const glm::vec3& color_mediodia) const
{
    // El de mediodía, por lo que deja pasar el aire (por canal) y por cuánto
    // del disco queda sobre el horizonte. De noche, (0, 0, 0): el sol no
    // ilumina (ni la difusa ni la especular), y el halo y la bruma, que son
    // proporcionales a uSolColor, también desaparecen.
    const float e = elevacion_sol();
    return color_mediodia * transmitancia_aire(e) * encendido_sol(e);
}

// =============================================================================
// La noche: la luna y el brillo del cielo (paso 2, decisión 28)
// =============================================================================

glm::vec3 DiaNoche::direccion_luna() const
{
    // Luna LLENA = la cara que vemos está toda iluminada por el sol, y eso pasa
    // cuando la Tierra queda entre los dos: la luna está del lado OPUESTO al
    // sol. Recorre el mismo círculo que el sol, medio día corrida: sale a las
    // 18:00 (cuando el sol se pone), pasa por el cenit a medianoche y se pone a
    // las 6:00.
    return -direccion_sol();
}

float DiaNoche::elevacion_luna() const
{
    return -elevacion_sol();
}

glm::vec3 DiaNoche::color_luna(const glm::vec3& color_mediodia) const
{
    // Como el sol (color_sol): su luz cruza el MISMO aire, así que se atenúa
    // con la misma transmitancia y sale rojiza cerca del horizonte (la luna
    // llena sale anaranjada). En vez de encendido_sol(), encendido_luna(): la
    // luna recién ilumina cuando el sol se apagó. (Con el sol a -1° o más
    // abajo la luna está a +1° o más arriba: su propio disco ya está entero
    // sobre el horizonte.)
    const float e_luna = elevacion_luna();
    return color_mediodia * kLunaLlena * transmitancia_aire(e_luna)
           * encendido_luna(elevacion_sol());
}

bool DiaNoche::luz_de_luna() const
{
    // Con el sol a -1° o más abajo, su luz es 0 (encendido_sol) y la que puede
    // iluminar es la de la luna (que arranca en 0 justo ahí).
    return elevacion_sol() <= kLunaEmpieza;
}

LuzDirecta DiaNoche::luz_directa(const glm::vec3& color_mediodia) const
{
    // UNA sola luz direccional para toda la escena (como pide la guía), que
    // de día es el sol y de noche la luna. Los shaders no cambian: iluminan
    // con lo que reciban en uSolDir/uSolColor, y el halo del cielo dibuja su
    // disco ahí (de noche, la luna).
    LuzDirecta luz;
    if (luz_de_luna()) {
        luz.direccion = direccion_luna();
        luz.color     = color_luna(color_mediodia);
        luz.es_luna   = true;
    } else {
        luz.direccion = direccion_sol();
        luz.color     = color_sol(color_mediodia);
        luz.es_luna   = false;
    }
    return luz;
}

glm::vec3 DiaNoche::brillo_cielo() const
{
    // La función libre (con la elevación del sol de ahora). El :: de adelante
    // pide la del espacio global: adentro de la clase, brillo_cielo a secas
    // sería este mismo método.
    return ::brillo_cielo(elevacion_sol());
}

// =============================================================================
// El crepúsculo (paso 3)
// =============================================================================

float DiaNoche::peso_crepusculo() const
{
    // Igual que brillo_cielo(): la función libre con la elevación de ahora (el
    // :: pide la función global y no este mismo método).
    return ::peso_crepusculo(elevacion_sol());
}

// =============================================================================
// Las estrellas (paso 4)
// =============================================================================

float DiaNoche::peso_estrellas() const
{
    // Como peso_crepusculo(): la función libre con la elevación de ahora.
    return ::peso_estrellas(elevacion_sol());
}
