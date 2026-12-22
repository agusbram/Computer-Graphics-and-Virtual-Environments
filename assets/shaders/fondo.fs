// Sin #version: desde el Práctico 09 la agrega la clase Shader a todas las etapas (ver Shader.cpp).

// -----------------------------------------------------------------------------
// fondo.fs — fragment shader del FONDO (Práctico 08, Partes 4 y 5 + opcional; Práctico 09)
//
// Pinta cada píxel del fondo por CAPAS, según su dirección d:
//   1. CIELO (por encima del horizonte): el cubemap (Parte 4) o el degradé 1D
//      por elevación (opcional), según uModoCielo (tecla K).
//   2. SUELO CONTINUADO (por debajo del horizonte, Parte 5): el rayo que sale
//      del ojo en la dirección d choca contra un PLANO HORIZONTAL INFINITO a la
//      altura media del terreno; ahí se lee la textura del pasto con la MISMA
//      escala y el MISMO origen que la malla. Como la malla se dibuja antes y
//      más cerca, este suelo solo queda a la vista donde la malla no llega:
//      tapa la "banda" del problema de la altitud.
//
// ESCENA Z-ARRIBA: la guía usa y como altura; acá la altura es z. Entonces:
//   - "debajo del horizonte" es d.z < 0 (la guía: d.y < 0);
//   - el plano del suelo es z = altura del terreno (la guía: y = ys);
//   - el punto del suelo es (x, y) (la guía: (x, z)).
// El cubemap de OpenGL, en cambio, tiene "arriba" en +Y: para leerlo se
// reacomoda la dirección con a_cubemap().
//
// Práctico 09 (Parte 1): el programa se arma con
//   #version + iluminacion.glsl + fondo.fs
// La niebla que estaba repetida acá se borró: el suelo continuado usa la del
// código común, la MISMA que la malla (si no, se vería el borde). Para eso hace
// falta el punto del suelo en MUNDO, P = uOjo + t·d (uOjo viene del código
// común: por eso este archivo NO lo declara, sería una redefinición).
//
// Práctico 09 (Parte 2): el suelo continuado se ILUMINA con la misma función y
// el mismo material que la malla (iluminar_suelo, código común). Su normal es
// la de un plano horizontal: (0, 0, 1) en esta escena Z-arriba (la guía dice
// (0, 1, 0) porque usa Y arriba). El CIELO no se ilumina: el cubemap ya es la
// foto de un cielo iluminado.
//
// Práctico 09 (Parte 4): la niebla EXPONENCIAL llega a los dos colores del fondo:
//   - SUELO CONTINUADO: con aplicar_niebla() en su punto P(t), como la malla.
//     Como t crece sin límite hacia el horizonte, f -> 1: el suelo llega al
//     horizonte con el color de la niebla.
//   - CIELO, solo CERCA DEL HORIZONTE: las direcciones del cubemap no tienen
//     una distancia, así que no se usa aplicar_niebla(): la mezcla depende de
//     la ELEVACIÓN. En el horizonte (elevación 0) f = 1 y el cielo vale lo
//     mismo que el suelo lejano: desaparece la línea recta que se veía en el
//     Práctico 08 (Practico08-Consultas.md, pregunta 22).
//
// Práctico 09 (Parte 5): CORRECCIÓN GAMMA. Los dos colores del fondo entran en
// LINEAL (a_lineal) y el resultado sale en sRGB (a_srgb):
//   - el CIELO no se ilumina, pero pasa igual por la conversión final: si no se
//     lo pasara antes a lineal, saldría más claro y desaturado ("lavado"). Con
//     las dos conversiones, a_srgb(a_lineal(c)) = c: el cielo se ve IGUAL con
//     y sin la corrección (es una verificación de la guía);
//   - el SUELO CONTINUADO: la textura del pasto a lineal, igual que la malla.
//
// Práctico 09, opcional "HALO DEL SOL" (decisiones 20 a 24, tecla Y):
//   - con_halo_sol(cielo, d): un DISCO de 2° (el real mide 0,53°: se veía muy chico) y un RESPLANDOR
//     alrededor de uSolDir, la dirección de la que viene la luz. Va sobre el
//     cielo en lineal (es luz). Se ve sobre el degradé (que no tiene sol) y
//     cuando O/P alejan la luz del sol pintado; sobre el sol pintado casi no
//     se ve, porque esa zona de la foto ya es blanco saturado.
//   - cerca del horizonte el halo se funde con la niebla como el resto del
//     cielo, y la mezcla usa color_niebla(d) (código común), la misma que el
//     suelo lejano: con la tecla Y en "completo", la bruma se aclara hacia el
//     sol, en el cielo y en el suelo por igual (sin costura).
//
// Práctico 09, opcional "CICLO DÍA/NOCHE" (paso 1): el sol se mueve con la hora
// y su color cambia (más cálido y débil cerca del horizonte, apagado de noche).
// Este archivo no calcula nada de eso: el halo ya seguía a uSolDir y a
// uSolColor. Lo único que cambió es el DISCO, que ahora se pinta con el TONO
// del sol (con_halo_sol): si no, al atardecer la pantalla lo recortaba a blanco.
//
// Día/noche, paso 2 (LA NOCHE, decisión 28):
//   - el CIELO se multiplica por uBrilloCielo (código común): 1 de día, ~4 %
//     azulado de noche. Va en LINEAL, recién pasado a lineal y ANTES del halo
//     y de la niebla: es la luz del cielo la que baja, no la del astro (el
//     disco de la luna no se oscurece) ni la de la niebla (que ya llega
//     oscurecida, uNieblaColor, y tiene que coincidir con el suelo lejano).
//   - de noche uSolDir y uSolColor son los de la LUNA (la misma luz
//     direccional, DiaNoche::luz_directa): con_halo_sol() dibuja su disco y su
//     resplandor sin cambios, y la bruma de color_niebla() se aclara hacia ella.
//   - el SUELO CONTINUADO no cambia: se oscurece solo, porque lo ilumina la
//     misma luz (la luna, débil) y el mismo ambiente (ya oscurecido) que la malla.
//
// Día/noche, paso 3 (EL CREPÚSCULO, decisiones 29 y 32 a 34):
//   - un segundo degradé 1D, uDegradeCrepusculo (naranja rosado en el
//     horizonte, azul oscuro arriba; lo arma el Skybox igual que el del P08),
//     que se lee con la MISMA s (la elevación de d);
//   - el cielo (cubemap o degradé, ya en lineal) se MEZCLA hacia él con el peso
//     uCrepusculo: 0 de día y de noche, hasta 0,8 alrededor de la puesta. Con
//     0,8 y no 1, las nubes del cubemap se siguen viendo, teñidas (decisión 33);
//   - el tinte es el mismo hacia cualquier lado (decisión 32): el lado del sol
//     sale más naranja por la bruma de color_niebla() y el halo, que siguen
//     al color del sol;
//   - va ANTES del brillo del cielo: el tinte se oscurece junto con el cielo
//     a medida que anochece. Y antes de la niebla: cerca del horizonte el
//     cielo se funde con uNieblaColor, que main ya mezcló hacia el horizonte
//     del crepúsculo con el MISMO peso (sin franja).
//
// Día/noche, paso 4 (LAS ESTRELLAS, decisiones 30 y 35 a 41): estrellas() las
// GENERA acá mismo, sin ninguna imagen (procedurales): una grilla 3D sobre el
// cielo y una función hash que decide, celda por celda, si hay estrella, dónde,
// cuánto brilla y de qué color. Se SUMAN al cielo (son luz) después del brillo
// del cielo (no se oscurecen con él: su peso es uEstrellas) y antes del halo
// (el disco de la luna las tapa) y de la niebla (se funden con el horizonte).
//
// Opcional 3, LA CURVATURA DE LA TIERRA (decisiones 42 a 47; las cuentas, en
// curvatura.glsl, que se pega antes de este archivo). Solo visual:
//   - el SUELO CONTINUADO ya no es un plano: el rayo choca con una ESFERA de
//     radio uRadioTierra, tangente al suelo debajo del ojo
//     (distancia_al_suelo), y su normal es la de la esfera (vertical_local).
//     Decisión 42: la malla del terreno se curva con la MISMA esfera
//     (terreno.vs);
//   - el HORIZONTE REAL baja: a 5 km, 2,3° por debajo de la horizontal. Entre
//     él y la horizontal, los rayos pasan por encima de la esfera y se ve
//     CIELO: el del horizonte, "estirado" hacia abajo (decisión 43; el
//     cubemap tiene ahí un reflejo del cielo que no se usa);
//   - la BRUMA del cielo (la niebla de la Parte 4) arranca en el horizonte
//     real, no a la altura del ojo (decisión 44), y las estrellas llegan hasta él.
// Sin curvatura (tecla F1, uRadioTierra = 0), todo queda como antes.
// -----------------------------------------------------------------------------

// ENTRADA (in): la dirección de este píxel, interpolada desde fondo.vs (en el
// MUNDO, Z arriba). No es unitaria: se normaliza en main.
in vec3 vDireccion;

// SALIDA (out): el color final de este píxel (cielo o suelo continuado).
out vec4 FragColor;

layout (binding = 0) uniform samplerCube uCielo;          // unidad 0: el cubemap
layout (binding = 1) uniform sampler2D   uTexturaSuelo;   // unidad 1: el pasto (el mismo de la malla)
layout (binding = 2) uniform sampler1D   uDegrade;        // unidad 2: degradé (opcional)
layout (binding = 3) uniform sampler1D   uDegradeCrepusculo; // unidad 3: degradé del crepúsculo
                                                          // (P09, día/noche paso 3; sRGB)

uniform int   uModoCielo;        // 0 = cubemap, 1 = degradé 1D (tecla K)
uniform int   uSueloContinuado;  // 1 = suelo continuado, 0 = no (tecla G: se ve la banda)
uniform vec2  uOjoUV;            // posición (x, y) del ojo en el mundo, MÓDULO el período de
                                 // las (u, v) del terreno (Terrain::kPeriodoUV), unidades de escena
uniform float uAlturaOjo;        // altura del ojo SOBRE el plano del suelo (unidades de escena)
uniform float uTamTesela;        // tamaño de una tesela (el mismo uTamTesela del terreno)
uniform int   uNieblaCielo;      // P09, Parte 4: 1 = el cielo se funde con la niebla cerca del
                                 // horizonte; 0 = no, como el P08 (tecla J, para comparar)

// La luz (uSolDir, uSolColor, uAmbiente, uModoSuelo, iluminar_suelo), la niebla
// (uNieblaColor, uVisibilidad, aplicar_niebla, color_niebla), la posición del
// ojo en mundo (uOjo), la corrección gamma (uGamma, a_lineal, a_srgb; Parte 5),
// el modo del halo (uHalo, tecla Y), el brillo del cielo (uBrilloCielo,
// día/noche paso 2), el peso del crepúsculo (uCrepusculo, paso 3) y las
// estrellas (uEstrellas y uGiroEstrellas, paso 4) vienen de iluminacion.glsl.
// La curvatura de la Tierra (uRadioTierra, distancia_al_suelo, vertical_local,
// seno_horizonte; opcional 3) viene de curvatura.glsl.

// Opcional 3 (decisión 43): hasta dónde se lee el CUBEMAP hacia abajo cuando
// hay curvatura: el seno de 0,3° sobre la horizontal. Debajo del horizonte el
// cubemap trae el REFLEJO del cielo (más claro: de (191, 204, 227) justo arriba
// pasa a (207, 216, 231) y a (231, 241, 253), con nubes y sol reflejados). Y el
// filtrado lineal mezcla filas vecinas: leyendo a 0,3° (2 o 3 filas por encima
// del borde) no se cuela nada del reflejo. Más abajo se repite ese color: el
// cielo del horizonte "estirado" hasta el horizonte real.
const float CIELO_Z_MIN = 0.0052;   // sen(0,3°)

// Opcional 3 (decisión 43, ajustada al probarla): repetir SOLO esa fila del
// cubemap hacia abajo hacía RAYAS verticales, porque cada nube del horizonte se
// estiraba como una cortina (se veía con la Tierra exagerada o sin niebla). Por
// eso, en el primer grado por debajo de la horizontal, el cielo se FUNDE con el
// color PROMEDIO del horizonte del cubemap: el del degradé del P08 en s = 0, que
// es el mismo de la niebla (Skybox::color_horizonte). Más abajo, una bruma
// pareja, como la que se ve de verdad mirando hacia abajo desde un avión.
const float CIELO_FUNDIDO = 0.0175;   // sen(1°): en cuánto se funde con el promedio

// Dirección de NUESTRA escena (Z arriba) -> convención del cubemap (Y arriba).
// (x, y, z) -> (x, z, -y) es una ROTACIÓN de -90° alrededor del eje X: lleva
// nuestro "arriba" (+Z) al "arriba" del cubemap (+Y). Al ser una rotación (y no
// un simple intercambio de ejes) no espeja la imagen.
// Lo que se rota es el VECTOR DIRECCIÓN d (hacia dónde mira este píxel), no la
// imagen ni la geometría: se reescribe la MISMA dirección en los ejes del
// cubemap, para que texture() lea el texel correcto. Ejemplos:
//   arriba    (0, 0, 1) -> (0, 1, 0)  = cara +Y (top)
//   hacia +Y  (0, 1, 0) -> (0, 0, -1) = cara -Z (back)
//   hacia +X  (1, 0, 0) -> (1, 0, 0)  = cara +X (right; el eje de giro no cambia)
// (Rotación de -90° alrededor de X: y' = z, z' = -y. El cambio "a secas"
// (x, z, y) sería un ESPEJO, con determinante -1: el cielo se vería reflejado.)
vec3 a_cubemap(vec3 d)
{
    return vec3(d.x, d.z, -d.y);
}

// --- Opcional: el HALO DEL SOL (decisiones 20, 21 y 22) ----------------------
// El sol "de la luz": un disco y un resplandor alrededor de uSolDir, la
// dirección de la que viene la luz que ilumina la escena (la misma L de
// iluminar()). El cubemap trae un sol PINTADO, pero es parte de la foto: no se
// mueve con O/P ni con la hora, y el degradé (tecla K) no tiene ninguno. El
// halo marca siempre de dónde viene la luz de verdad.
//
// Todo se mide con el ÁNGULO entre la dirección del píxel (d) y la del sol:
//   coseno = d · uSolDir   (las dos unitarias)   ->   ángulo = acos(coseno)
//
// 1. DISCO (decisión 21): 2° de diámetro, radio 1°. Con la cámara de 45° de
//    campo vertical en 600 px, 1° son ~12,6 px: el disco mide ~25 px.
//    Visto desde la Tierra el sol mide 0,53° (radio 0,265°), y se probó
//    primero así: ~7 px, que se veían MUY CHICOS. El sol que percibimos parece
//    más grande que su tamaño geométrico porque encandila: su luz se
//    desparrama en el ojo (o en la lente) y lo agranda. La pantalla no puede
//    reproducir ese brillo, así que, como en los simuladores y los juegos, el
//    disco se dibuja más grande (unas 4 veces).
//    (El 27-nov se volvió a probar el tamaño real, ya también con la luna, y
//    se prefirió quedarse con 2° para los dos.)
//    El borde se suaviza con smoothstep en ~0,16° (~2 px): sin eso quedaría
//    escalonado, porque el MSAA solo suaviza los bordes de los triángulos, no
//    lo que pinta el shader adentro de uno.
//    Su brillo (K_DISCO) es MUCHO mayor que el del cielo: el sol real es
//    miles de veces más brillante. Pasado 1, la pantalla lo recorta: el disco
//    queda blanco aunque esté sobre una nube clara.
//    Ciclo día/noche (paso 1): con el disco SUMADO al cielo, la pantalla lo
//    recortaba a blanco también al atardecer: con el sol a 5°, 20 × (0,61
//    0,35 0,11) = (12 7 2,2) -> blanco, aunque la luz ya fuera naranja. Por
//    eso ahora el disco TAPA al cielo de atrás (mix) con el TONO del sol: su
//    color dividido por el canal mayor, es decir, el color a pleno brillo
//    (a 5°: (1 0,58 0,18), naranja). Y lo tapa según su brillo: de día,
//    20 × 0,9 = 18 -> del todo (blanco, como antes); cuando el sol se apaga
//    debajo del horizonte deja de tapar y el disco desaparece.
// 2. RESPLANDOR (decisión 20): la luz del sol que el aire dispersa apenas
//    hacia los costados (la misma física que la bruma de color_niebla, pero
//    de cerca del sol). Dos términos con la forma max(coseno, 0)^n, que vale
//    1 en el sol y cae con el ángulo; cuanto más grande n, más angosto:
//      corona  : n = 500 -> cae a la mitad a ~3°: el brillo pegado al disco
//                (con el disco de 0,53° era n = 2000, mitad a ~1,5°; con el
//                disco de 2° quedaba casi toda adentro y se ensanchó);
//      aureola : n = 40  -> cae a la mitad a ~11°: el cielo más claro alrededor.
//    Sus brillos son BAJOS a propósito: junto al borde del disco suman ~0,25
//    (de 1). El cielo ya es claro (el azul del degradé alrededor del sol vale
//    ~0,87 en pantalla, ~0,7 en lineal: le falta poco para el tope); con un
//    resplandor fuerte, todo alrededor del sol se recorta a blanco y el disco
//    se pierde adentro de una mancha. Probado: con la corona en 1,0 la mancha
//    blanca medía 34 px (~2,7°) y el disco de 7 px no se distinguía. Con
//    ~0,25 alrededor queda un celeste muy claro y el disco, blanco, se ve.
//
// Todo sigue a uSolColor (decisión 22): si el sol cambia de color o se apaga,
// el halo lo sigue. Va en LINEAL (después de a_lineal(cielo) y antes de
// a_srgb), como toda la luz desde la Parte 5: el resplandor se SUMA (es luz) y
// el disco TAPA (ver arriba).
//
// LA LUNA (día/noche, paso 2): de noche uSolDir y uSolColor son los de la luna
// llena, y esta misma función la dibuja. Su luz es ~8 % de la del sol, pero el
// disco igual queda OPACO (20 × 0,085 = 1,7 > 1) y con su tono: un disco
// celeste pálido a pleno brillo sobre el cielo oscuro, como se ve una luna
// llena. Recién salida, su luz es rojiza (cruza mucho aire) y débil: el disco
// aparece de a poco y anaranjado. El resplandor, en cambio, es tenue (~0,02):
// un halo apenas visible alrededor, como el de la luna con algo de bruma.
// (El disco mide 2°, igual que el del sol: la luna real también mide ~0,5°.)
const float SOL_RADIO = radians(1.0);      // radio angular del disco: diámetro 2° (el real: 0,53°)
const float SOL_BORDE = radians(0.08);     // medio ancho del borde suavizado (~2 px en total)
const float K_DISCO   = 20.0;              // brillo del disco (× uSolColor): pasado 1, tapa del todo
const float K_CORONA  = 0.15;              // brillo de la corona, junto al disco
const float N_CORONA  = 500.0;             // ancho de la corona: mitad a ~3°
const float K_AUREOLA = 0.12;              // brillo de la aureola
const float N_AUREOLA = 40.0;              // ancho de la aureola: mitad a ~11°

// Devuelve el cielo (lineal) con el halo encima.
vec3 con_halo_sol(vec3 cielo, vec3 d)
{
    float coseno = dot(d, uSolDir);                      // 1 = mirando justo al sol
    float angulo = acos(clamp(coseno, -1.0, 1.0));       // ángulo con el sol, radianes
    // Disco: 1 adentro, 0 afuera, con el borde suavizado.
    float disco  = 1.0 - smoothstep(SOL_RADIO - SOL_BORDE, SOL_RADIO + SOL_BORDE, angulo);
    // El TONO del sol: su color con el canal mayor llevado a 1. De noche
    // uSolColor = 0: el max(..., 1e-6) evita dividir por cero (y la opacidad
    // da 0 igual, así que el tono no se usa).
    float mayor     = max(uSolColor.r, max(uSolColor.g, uSolColor.b));
    vec3  tono      = uSolColor / max(mayor, 1.0e-6);
    // Cuánto TAPA el disco al cielo de atrás: su brillo (K_DISCO × el canal
    // mayor del sol), hasta 1. Con el sol de día, ya en el borde suavizado
    // pasa de 1 (por eso el borde se ve igual que cuando se sumaba).
    float opacidad  = clamp(disco * K_DISCO * mayor, 0.0, 1.0);
    cielo = mix(cielo, tono, opacidad);
    // El RESPLANDOR: luz que se SUMA (corona + aureola), con el color del sol.
    float c = max(coseno, 0.0);                          // del lado opuesto al sol, nada
    cielo += uSolColor * (K_CORONA * pow(c, N_CORONA) + K_AUREOLA * pow(c, N_AUREOLA));
    return cielo;
}

// --- Día/noche, paso 4: LAS ESTRELLAS (decisiones 30 y 35 a 41) ---------------
//
// LA IDEA, con un ejemplo. Imaginá el cielo como una pelota de radio EST_N = 40
// metida en una grilla de cubitos de lado 1 (decisión 35). Cada cubito que la
// pelota atraviesa es una CELDA, y cada celda tiene, o no, UNA estrella. Para
// pintar un píxel que mira en la dirección d:
//   1. p = d · 40 es el punto de la pelota que se ve en ese píxel. Por
//      ejemplo, mirando al cenit, p = (0, 0, 40): está en la celda (0, 0, 40)
//      (floor de cada coordenada; si no, la de al lado).
//   2. Para cada celda, una función HASH (ver pcg3d) da números "al azar" pero
//      FIJOS: la misma celda da siempre los mismos. De ahí sale si hay
//      estrella, dónde está adentro de la celda, cuánto brilla y su color. Así
//      el cielo es siempre el mismo, sin guardar ninguna imagen.
//   3. Si la estrella está a menos de ~1 px de p, el píxel se pinta con su luz.
// Con 40, una celda mide 1/40 rad = 1,43° (~18 px). Se descartó la grilla de
// latitud y longitud: las celdas se achican hacia los polos y ahí se
// amontonarían las estrellas. Con los cubitos la densidad es casi pareja
// (medido: cambia ~7 % entre la dirección de un eje y una diagonal).
//
// GIRAN CON EL SOL (decisión 30): antes de todo, d se lleva al "mapa de
// estrellas" fijo con uGiroEstrellas (el giro del sol, al revés; lo calcula
// DiaNoche::giro_estrellas). Si a las 21:00 el cielo giró 225° desde las 6:00,
// el píxel mira la parte del mapa que estaba 225° "más atrás".
//
// CUÁNTAS (decisión 36): de las ~40 000 celdas que corta la pelota quedan
// ~18 000 que pueden tener estrella (ver "la estrella cae en su celda", abajo).
// Con una probabilidad de 0,11 por celda quedan ~2000 en todo el cielo, como
// las que se ven a simple vista en una noche oscura. Con la cámara de 45° entran
// ~150 en la pantalla.
const float EST_N    = 40.0;   // radio de la pelota, en celdas: una celda = 1/40 rad = 1,43°
const float EST_PROB = 0.11;   // probabilidad de que una celda tenga estrella (-> ~2000)

// BRILLO (decisión 36): la mayoría tenues y unas pocas brillantes, como en el
// cielo de verdad (hay muchas más estrellas débiles que fuertes). Con un número
// al azar u en [0, 1), b = u^4 queda casi siempre chico: la mitad de las
// estrellas tiene b < 0,06 y solo 1 de cada 10 pasa de 0,66. El brillo va de
// EST_BRILLO_MIN (las más débiles, que apenas se distinguen del cielo de noche)
// a EST_BRILLO_MAX (blanco pleno). Es luz LINEAL (se suma al cielo en lineal).
const float EST_POTENCIA   = 4.0;     // b = u^4: cuanto mayor, más estrellas débiles
const float EST_BRILLO_MIN = 0.015;   // brillo de la más débil (lineal; el cielo de noche vale ~0,01)
const float EST_BRILLO_MAX = 1.0;     // brillo de la más fuerte (lineal: blanco)

// TAMAÑO (decisión 30: de 1 a 2 px). La estrella es un punto, pero dibujada de
// un solo píxel PARPADEA al girar la cámara: cae a veces justo en un píxel y a
// veces entre cuatro. Por eso se dibuja como una pequeña campana (gaussiana,
// e^-(dist/σ)²), que reparte su luz entre los píxeles vecinos de forma suave.
// σ se mide en PÍXELES (la cuenta usa el tamaño de un píxel en la grilla, px,
// que da la GPU): la estrella mide lo mismo en pantalla aunque la ventana
// cambie de tamaño. Más brillante, un poco más grande, como en una foto.
// Con σ = 0,8 px, la parte que brilla más de la mitad mide ~1,3 px; con 1,1 px,
// ~1,8 px.
const float EST_SIGMA_MIN_PX = 0.8;   // σ de la más débil, en píxeles
const float EST_SIGMA_MAX_PX = 1.1;   // σ de la más brillante, en píxeles

// COLOR (decisión 37): blancas con un leve tinte al azar, entre azulado (las
// estrellas más calientes) y amarillento (las más frías). Leve: el canal más
// débil queda en 0,75 o más; si no, parecerían luces de colores.
const vec3 EST_AZULADA     = vec3(0.80, 0.88, 1.00);
const vec3 EST_AMARILLENTA = vec3(1.00, 0.90, 0.75);

// NUBES (decisión 39): hay estrellas en todo el cielo, pero las nubes del
// cubemap las atenúan, sin taparlas del todo. No hay un dato aparte de "nube":
// se mira el COLOR de la foto en esa dirección, cuánto más azul que rojo es
// (B - R, en sRGB). Medido en el cubemap del proyecto (en 0-255):
//   cielo limpio (105, 118, 154) -> 49      bruma (178, 182, 198) -> 20
//   nube espesa  (232, 232, 234) ->  2
// nube = 1 - smoothstep(5, 45, B - R) (en 0-255): 0 en el cielo limpio, 1 en la
// nube espesa, una S en el medio. Visibilidad = 1 - 0,8 · nube:
//   cielo limpio -> 100 %     bruma -> ~45 %     nube espesa -> 20 %
// El 80 % es el mismo criterio de la decisión 33. Cerca del horizonte la foto
// es más pálida (B - R ~ 28): ahí las estrellas se atenúan un poco, como en la
// realidad (la luz cruza más aire). Sobre el degradé (tecla K) no hay nubes.
const float EST_AZUL_NUBE   = 5.0 / 255.0;    // B - R de una nube espesa (y menos): nube = 1
const float EST_AZUL_LIMPIO = 45.0 / 255.0;   // B - R del cielo limpio (y más): nube = 0
const float EST_TAPA_NUBE   = 0.8;            // cuánto tapa la nube más espesa (decisión 39)

// HASH: tres números enteros -> tres números "al azar". Es PCG3D (Jarzynski y
// Olano, "Hash Functions for GPU Rendering", 2020): multiplica, suma y corre
// bits de forma que un cambio mínimo en la entrada (la celda de al lado)
// cambia todo el resultado. No hay nada aleatorio de verdad: la misma celda
// da siempre lo mismo, y por eso las estrellas no cambian de un cuadro a otro.
// Se usa la versión con enteros (y no la clásica fract(sin(...)) de los
// ejemplos de shaders) porque da lo mismo en todas las placas de video: la
// del seno depende de cómo calcula cada GPU el seno de números grandes.
uvec3 pcg3d(uvec3 v)
{
    v = v * 1664525u + 1013904223u;
    v.x += v.y * v.z;  v.y += v.z * v.x;  v.z += v.x * v.y;
    v ^= v >> 16u;
    v.x += v.y * v.z;  v.y += v.z * v.x;  v.z += v.x * v.y;
    return v;
}

// Los tres enteros del hash, como números en [0, 1): se quedan los 24 bits
// más altos (los que entran exactos en un float) y se dividen por 2^24.
vec3 al_azar(uvec3 h)
{
    return vec3(h >> 8u) / 16777216.0;
}

// La LUZ de las estrellas que se ve en la dirección d (unitaria, mundo), en
// lineal, para SUMAR al cielo. cubo_srgb es el color del cubemap en esa
// dirección (sin convertir): de ahí sale cuánta nube hay. z_horizonte es el
// seno de la elevación del horizonte real (opcional 3; 0 sin curvatura): las
// estrellas llegan hasta él.
vec3 estrellas(vec3 d, vec3 cubo_srgb, float z_horizonte)
{
    // De día (uEstrellas = 0, o tecla Z apagada) no hay nada que calcular.
    // uEstrellas es un uniform: todos los píxeles toman el mismo camino.
    if (uEstrellas <= 0.0) {
        return vec3(0.0);
    }

    // 1. La dirección en el MAPA de estrellas (sin el giro del cielo) y el
    //    punto de la pelota de radio EST_N que se ve en este píxel.
    vec3 p = (uGiroEstrellas * d) * EST_N;
    // Cuánto mide UN PÍXEL en la pelota: cuánto cambia p de este píxel al de
    // al lado (dFdx) o al de arriba (dFdy). La GPU lo sabe porque pinta los
    // píxeles de a grupos de 2x2. Con 800 x 600 y 45°, ~0,05 celdas.
    // (Tiene que ir ANTES de cualquier if que dependa del píxel: dentro de
    // uno, los vecinos pueden no estar calculando lo mismo.)
    float px = max(length(dFdx(p)), length(dFdy(p)));

    // 2. Las celdas que pueden tener una estrella pegada a p: las 8 que tocan
    //    el cubito de lado 1 centrado en p (floor(p - 0,5) y sus vecinas hacia
    //    +x, +y, +z). Mirar solo la celda de p no alcanza: una estrella cerca
    //    del borde de su celda se vería CORTADA (sus píxeles de un lado caen
    //    en la celda vecina). La estrella más grande mide ~0,2 celdas, menos
    //    que medio cubito: con estas 8 se la encuentra entera.
    vec3 base = floor(p - 0.5);
    vec3 luz  = vec3(0.0);
    for (int i = 0; i < 8; ++i) {
        // i en binario (de 000 a 111) dice hacia qué lado correrse en x, y, z.
        vec3  celda = base + vec3(i & 1, (i >> 1) & 1, (i >> 2) & 1);
        // La celda como 3 enteros sin signo (las negativas dan la vuelta: -1
        // es 4294967295; da igual, solo tiene que ser siempre el mismo número).
        uvec3 h1    = pcg3d(uvec3(ivec3(celda)));
        vec3  u1    = al_azar(h1);      // x: ¿hay estrella?   y: brillo   z: color
        if (u1.x >= EST_PROB) {
            continue;                   // esta celda no tiene estrella (el 89 %)
        }
        // DÓNDE está: un punto al azar adentro del cubito (otra pasada del
        // hash, para tener 3 números más), llevado a la pelota (normalize ·
        // EST_N). La estrella CAE EN SU CELDA solo si al llevarla a la pelota
        // no se pasó a otra: si se pasó, esta celda no tiene estrella. Así
        // cada estrella pertenece a UNA celda (la de su lugar en el cielo) y
        // la búsqueda de arriba la encuentra siempre entera.
        vec3 q = normalize(celda + al_azar(pcg3d(h1))) * EST_N;
        if (floor(q) != celda) {
            continue;
        }
        // Cuánto brilla (decisión 36) y su tamaño, en celdas (σ en píxeles × px).
        float b      = pow(u1.y, EST_POTENCIA);
        float brillo = mix(EST_BRILLO_MIN, EST_BRILLO_MAX, b);
        float sigma  = mix(EST_SIGMA_MIN_PX, EST_SIGMA_MAX_PX, b) * px;
        // La campana: 1 en el centro de la estrella, ~0,37 a σ, casi 0 a 3σ.
        // length(q - p) es la distancia sobre la pelota (en celdas).
        float dist   = length(q - p) / sigma;
        float perfil = exp(-dist * dist);
        // El color (decisión 37): entre azulado y amarillento, al azar.
        vec3  color  = mix(EST_AZULADA, EST_AMARILLENTA, u1.z);
        luz += color * (brillo * perfil);
    }

    // 3. Las NUBES (decisión 39): la visibilidad según cuánto más azul que rojo
    //    es la foto en esta dirección. Sobre el degradé (K) no hay nubes.
    float nube = 0.0;
    if (uModoCielo == 0) {
        nube = 1.0 - smoothstep(EST_AZUL_NUBE, EST_AZUL_LIMPIO, cubo_srgb.b - cubo_srgb.r);
    }
    float visibilidad = 1.0 - EST_TAPA_NUBE * nube;

    // 4. Cuánto se ven según la hora (uEstrellas, decisión 38) y solo por
    //    encima del horizonte (con la niebla y el suelo continuado apagados,
    //    N y G, por debajo se ve el cielo: ahí no hay estrellas). Opcional 3:
    //    el horizonte REAL (z_horizonte); sin curvatura es 0, como antes.
    //    step(borde, x) vale 0 si x < borde y 1 si no.
    return luz * visibilidad * uEstrellas * step(z_horizonte, d.z);
}

void main()
{
    // La dirección interpolada no es unitaria: para la elevación y la
    // intersección hace falta normalizarla (el cubemap no lo necesita).
    vec3 d = normalize(vDireccion);

    // Opcional 3 (la CURVATURA, decisiones 42 a 44): el HORIZONTE REAL. Con la
    // Tierra curva, la visual que roza el suelo pasa por DEBAJO de la
    // horizontal. z_horizonte es el seno de su elevación (seno_horizonte, en
    // curvatura.glsl): a 5 km de altura, −0,0396 (2,27° por debajo); a 200 m,
    // −0,008 (0,45°). Sin curvatura (tecla F1), 0: el horizonte a la altura
    // del ojo, como antes. Lo usan las estrellas y la bruma del cielo.
    float z_horizonte = seno_horizonte(uAlturaOjo);

    // --- 1. Cielo: cubemap o degradé ---------------------------------------
    // Opcional 3 (decisión 43): con curvatura, entre el horizonte real y la
    // horizontal se ve CIELO. Ahí el cubemap trae el REFLEJO del cielo (un
    // espejo de agua que no es parte de la escena), así que se lo lee como
    // mucho hasta CIELO_Z_MIN (0,3° sobre la horizontal): más abajo se repite
    // ese color, la bruma pálida del horizonte "estirada" hacia abajo, que en
    // el primer grado se funde con el color promedio (CIELO_FUNDIDO). La
    // dirección no hace falta normalizarla: el cubemap solo usa hacia dónde
    // apunta. Sin curvatura se lee como antes. (Es un if de un UNIFORM: todos
    // los píxeles toman el mismo camino, y la textura se lee igual siempre.)
    vec3 d_cielo = d;
    if (uRadioTierra > 0.0) {
        d_cielo.z = max(d.z, CIELO_Z_MIN);
    }
    vec3 cielo_cubo = texture(uCielo, a_cubemap(d_cielo)).rgb;   // color del cubemap en esa dirección
    // Degradé por ELEVACIÓN: asin(d.z) va de -90° a +90°; s = 0 en el horizonte
    // y 1 en el cenit. Debajo del horizonte el clamp deja s = 0 (color del
    // horizonte), que es lo que se ve si el suelo continuado está apagado.
    float elevacion  = asin(clamp(d.z, -1.0, 1.0));
    float s          = clamp(elevacion / radians(90.0), 0.0, 1.0);
    vec3 cielo_degr  = texture(uDegrade, s).rgb;                        // color del degradé
    // Opcional 3 (decisión 43): debajo de la horizontal, el cubemap se funde
    // con el color promedio de su horizonte, que es justo lo que da el degradé
    // ahí (s = 0, el clamp de arriba). "bajo" vale 0 en la horizontal y llega a
    // 1 un grado más abajo (smoothstep de −d.z: en GLSL el primer borde tiene
    // que ser el menor). Sin curvatura no cambia nada: ahí abajo está el suelo.
    if (uRadioTierra > 0.0) {
        float bajo = smoothstep(0.0, CIELO_FUNDIDO, -d.z);
        cielo_cubo = mix(cielo_cubo, cielo_degr, bajo);
    }
    vec3 cielo       = (uModoCielo == 1) ? cielo_degr : cielo_cubo;     // el cielo elegido (tecla K)
    // Día/noche, paso 3: el color del degradé del CREPÚSCULO en esta
    // elevación (la misma s). Se lee siempre, aunque el peso sea 0, por lo
    // mismo que las otras texturas (ver el comentario antes de elegir el
    // color, al final de main).
    vec3 cielo_crep  = texture(uDegradeCrepusculo, s).rgb;              // sRGB
    // P09 (Parte 5): el cielo elegido, a LINEAL (el cubemap es una foto y el
    // degradé se eligió mirando la pantalla: los dos están en sRGB). Así la
    // mezcla con la niebla de abajo se hace en lineal, como en el resto.
    cielo = a_lineal(cielo);
    // Día/noche, paso 3 (decisiones 29 y 33): el CREPÚSCULO. El cielo se
    // mezcla hacia el degradé naranja rosado -> azul oscuro con el peso de la
    // hora (0 de día y de noche; hasta 0,8 en la puesta). En LINEAL, como la
    // niebla: main mezcla el color de la niebla con el mismo peso y también
    // en lineal, así en el horizonte siguen coincidiendo. Ejemplo, en la
    // puesta (peso 0,8) y mirando al horizonte: 20 % del cielo de día + 80 %
    // del naranja rosado. Con peso 0 (tecla A apagada, o de día), mix devuelve
    // el cielo tal cual: igual que en el paso 2.
    cielo = mix(cielo, a_lineal(cielo_crep), uCrepusculo);
    // Día/noche, paso 2 (decisión 28): la luz del cielo según la altura del
    // sol. Es luz, así que se multiplica en LINEAL (como el ambiente y la
    // niebla en main): de noche, el azul del cielo queda en ~4 %, azul marino.
    // Antes del halo: el disco de la luna (o del sol) no se oscurece con él.
    // Con la gamma apagada (tecla C) se multiplica el sRGB: el cielo de noche
    // sale más oscuro que con la corrección, y la niebla igual (main hace la
    // misma cuenta con el mismo valor), así que tampoco hay franja.
    cielo *= uBrilloCielo;

    // Día/noche, paso 4 (decisiones 30 y 35 a 41): LAS ESTRELLAS. Son luz:
    // se SUMAN, en lineal. Van DESPUÉS del brillo del cielo (no se oscurecen
    // con él; cuánto se ven lo dice uEstrellas), ANTES del halo (el disco de
    // la luna, que tapa, queda delante de ellas) y ANTES de la niebla del
    // horizonte (cerca del horizonte se funden con ella, decisión 30). Con
    // curvatura, llegan hasta el horizonte real (z_horizonte).
    cielo += estrellas(d, cielo_cubo, z_horizonte);

    // Opcional (tecla Y): el HALO DEL SOL, en lineal (es luz: el resplandor se
    // suma; el disco tapa con el tono del sol). En los modos "completo" y
    // "solo el cielo"; en "sin halo", no. Va ANTES de la mezcla con la niebla
    // de abajo: cerca del horizonte se funde con la niebla como el resto del
    // cielo (decisión 23), y no queda cortado en seco contra el suelo cuando el
    // sol está bajo.
    if (uHalo != 2) {
        cielo = con_halo_sol(cielo, d);
    }

    // P09 (Parte 4): NIEBLA EN EL CIELO, solo en los primeros grados sobre el
    // horizonte. Con d unitaria, d.z es el SENO de la elevación (la guía dice
    // d.y porque usa Y arriba). smoothstep(0, 0.10, d.z) sube de 0 a 1, con
    // forma de S (sin quiebres), mientras d.z va de 0 a 0,10, o sea entre 0° y
    // asin(0,10) = 5,7° de elevación. Entonces:
    //   f_cielo = 1 - smoothstep(...):  1 en el horizonte (y debajo), 0 desde 5,7°.
    // En el horizonte el cielo vale EXACTAMENTE el color de la niebla, igual
    // que el suelo lejano (f -> 1): no queda ninguna línea entre los dos. Más
    // arriba de 5,7° el cielo queda como está. Con la niebla apagada (N,
    // uVisibilidad <= 0) o con J en "cielo sin niebla", no se mezcla.
    // Opcional "halo del sol": el color de la niebla es color_niebla(d) (código
    // común), el MISMO que usa aplicar_niebla() para el suelo lejano en esta
    // dirección. Con la tecla Y en "completo" se aclara hacia el sol; como el
    // cielo y el suelo usan la misma función, en el horizonte siguen valiendo
    // lo mismo.
    // Opcional 3 (decisión 44): la franja arranca en el horizonte REAL, no en
    // la horizontal: smoothstep(z_horizonte, z_horizonte + 0,10, d.z). La
    // bruma es más espesa mirando justo al horizonte real, porque esa visual
    // cruza el aire más denso (el de abajo). A 5 km la franja va de −2,3° a
    // +3,4°: a 2° sobre la horizontal el cielo pasa de 72 % niebla (antes) a
    // 16 %. En el horizonte real f = 1: el cielo vale lo mismo que el suelo más
    // lejano, que ahí ya es pura niebla (sin línea). Sin curvatura,
    // z_horizonte = 0: la franja de antes.
    if (uVisibilidad > 0.0 && uNieblaCielo == 1) {
        float f_cielo = 1.0 - smoothstep(z_horizonte, z_horizonte + 0.10, d.z);   // factor de niebla del cielo
        cielo = mix(cielo, color_niebla(d), f_cielo);
    }

    // --- 2. Suelo continuado: el rayo P(t) = ojo + t·d contra el suelo --------
    // Hasta la curvatura, el suelo era un PLANO a la altura media del terreno:
    //   ojo.z + t·d.z = z_suelo   ->   t = uAlturaOjo / (−d.z)
    // Opcional 3 (decisión 42): es una ESFERA de radio uRadioTierra, tangente a
    // ese plano justo debajo del ojo. distancia_al_suelo (curvatura.glsl) da el
    // primer choque del rayo con ella, o un número NEGATIVO si no la toca: si
    // mira hacia arriba o si pasa por encima del horizonte real (ahí, cielo).
    // Sin curvatura (F1) devuelve el plano de antes.
    float t   = distancia_al_suelo(d, uAlturaOjo);   // distancia del ojo al suelo (< 0: no lo toca)
    // Opcional 3: para el BORDE SUAVIZADO del horizonte (al final de main), los
    // píxeles que quedan apenas por encima del horizonte también necesitan un
    // color de suelo, aunque su rayo no lo toque: el del HORIZONTE, lo más
    // lejos que se ve. Con la esfera, la distancia al punto donde la visual la
    // roza, √(h·(2R + h)) (horizonte_distancia de C++); con el plano, el tope
    // de antes, h / 0,0001. (max(h, 0): con el ojo debajo del suelo no hay
    // suelo continuado, y así la raíz nunca es de un número negativo.)
    float h_ojo   = max(uAlturaOjo, 0.0);
    float t_borde = (uRadioTierra > 0.0) ? sqrt(h_ojo * (2.0 * uRadioTierra + h_ojo))
                                         : h_ojo / 1.0e-4;
    float t_suelo = (t > 0.0) ? t : t_borde;          // la distancia con la que se pinta el suelo
    // (x, y) del punto que se ve. Con la esfera, es su posición HORIZONTAL: la
    // malla baja sus vértices en vertical, sin cambiarles (x, y) ni la (u, v),
    // así que la textura sigue empalmando con la de la malla.
    vec2  xy  = uOjoUV + t_suelo * d.xy;             // punto del suelo visto en este píxel
    // MISMA regla que la malla: posición en el mundo / tamaño de la tesela. Hacia
    // el horizonte las (u, v) cambian muy rápido entre píxeles vecinos y el
    // mipmap usa niveles cada vez más chicos: queda el color promedio del pasto.
    // P09 (Parte 5): a LINEAL, igual que en la malla (terreno.fs).
    vec3 kd_suelo = a_lineal(texture(uTexturaSuelo, xy / uTamTesela).rgb);   // color del pasto (= kd), lineal
    // El mismo punto del suelo, pero en MUNDO (origen flotante), para el código
    // común: P = ojo + t·d. Su distancia al ojo es t (d es unitaria), la misma
    // que se usaba en el Práctico 08 (acá t_suelo: la t del rayo, o la del
    // horizonte en el borde). Sin curvatura, su altura es la del plano,
    // uOjo.z - uAlturaOjo; con ella, un poco más abajo: caida(r).
    vec3 P_suelo = uOjo + t_suelo * d;
    // P09 (Parte 2): la LUZ, con la MISMA función y el MISMO material que la
    // malla (kd = textura, ks = 0). Hasta la curvatura, con la normal del plano
    // horizontal, (0, 0, 1): como la luz es direccional, en todo el plano daba
    // el MISMO resultado que en una parte plana de la malla, y no se veía el
    // borde de la ventana de terreno (salvo donde la malla tiene relieve justo
    // en el borde; ahí lo disimula la niebla).
    // Opcional 3 (decisión 42): la normal es la de la ESFERA en ese punto, la
    // vertical local (curvatura.glsl): (0, 0, 1) debajo del ojo y cada vez más
    // inclinada hacia afuera (0,23° en el borde del clipmap, 2,3° en el
    // horizonte a 5 km). La malla inclina sus normales con el mismo giro
    // (terreno.vs), así que en el borde siguen coincidiendo. Sin curvatura,
    // vertical_local da (0, 0, 1): lo de antes.
    vec3 N_suelo = vertical_local(t_suelo * d.xy); // normal del suelo en ese punto (unitaria)
    vec3 suelo = iluminar_suelo(P_suelo, N_suelo, kd_suelo);
    suelo = aplicar_niebla(suelo, P_suelo);        // la MISMA niebla que la malla, DESPUÉS de la luz
                                                   // (P09, Parte 4: exponencial; hacia el horizonte t
                                                   // crece sin límite y f -> 1: el color de la niebla)

    // Las CUATRO texturas (tres hasta el día/noche, paso 3) se leyeron
    // siempre, ANTES de elegir: el filtrado con mipmaps compara coordenadas de
    // píxeles vecinos y dentro de un if eso no está definido. Recién ahora se
    // elige el color.
    // ¿Suelo o cielo? Hasta la curvatura: suelo si el rayo baja y el ojo está
    // por encima del suelo (d.z < 0 y uAlturaOjo > 0). Con curvatura, el
    // borde es el horizonte REAL: un rayo toca la esfera justo cuando
    // d.z < z_horizonte (el test lo verifica); entre el horizonte real y la
    // horizontal pasa por encima, y ahí se ve cielo (decisión 43). Sin
    // curvatura, z_horizonte = 0: lo de antes.
    // Opcional 3: el BORDE SUAVIZADO. Con curvatura, en pantalla ese borde es
    // una línea apenas CURVA (el horizonte real está debajo de la horizontal
    // y la perspectiva lo curva): elegido píxel por píxel salía escalonado,
    // con saltos de 1 px. El MSAA no lo arregla, porque solo suaviza los bordes
    // de los TRIÁNGULOS y este lo dibuja el shader (lo mismo que el disco del
    // sol, decisión 21). Entonces se mide a cuántos PÍXELES del borde está
    // este píxel: fwidth(d.z) es cuánto cambia d.z de un píxel al vecino
    // (~0,0013 cerca del horizonte). La "cobertura" del suelo va de 1 (todo
    // suelo) a 0 (todo cielo) a lo largo de un píxel centrado en el borde, y
    // ese píxel MEZCLA los dos colores. (fwidth va antes de cualquier if que
    // dependa del píxel, como dFdx en las estrellas.)
    float ancho_px  = max(fwidth(d.z), 1.0e-6);
    float cobertura = clamp(0.5 + (z_horizonte - d.z) / ancho_px, 0.0, 1.0);   // 1 = suelo, 0 = cielo
    if (uSueloContinuado != 1 || uAlturaOjo <= 0.0) {
        cobertura = 0.0;   // G apagada, o el ojo debajo del suelo: no hay suelo continuado
    }
    // (Con el operador ? en lugar de mix a secas: si no hay suelo, su color no
    // se usa para nada, ni siquiera multiplicado por 0.)
    vec3 color = (cobertura > 0.0) ? mix(cielo, suelo, cobertura) : cielo;   // color final (lineal)

    // P09 (Parte 5): AL FINAL, de vuelta a sRGB para la pantalla.
    FragColor = vec4(a_srgb(color), 1.0);
}
