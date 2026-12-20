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
// día/noche paso 2) y el peso del crepúsculo (uCrepusculo, paso 3) vienen de
// iluminacion.glsl.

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

void main()
{
    // La dirección interpolada no es unitaria: para la elevación y la
    // intersección hace falta normalizarla (el cubemap no lo necesita).
    vec3 d = normalize(vDireccion);

    // --- 1. Cielo: cubemap o degradé ---------------------------------------
    vec3 cielo_cubo = texture(uCielo, a_cubemap(d)).rgb;   // color del cubemap en esa dirección
    // Degradé por ELEVACIÓN: asin(d.z) va de -90° a +90°; s = 0 en el horizonte
    // y 1 en el cenit. Debajo del horizonte el clamp deja s = 0 (color del
    // horizonte), que es lo que se ve si el suelo continuado está apagado.
    float elevacion  = asin(clamp(d.z, -1.0, 1.0));
    float s          = clamp(elevacion / radians(90.0), 0.0, 1.0);
    vec3 cielo_degr  = texture(uDegrade, s).rgb;                        // color del degradé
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
    if (uVisibilidad > 0.0 && uNieblaCielo == 1) {
        float f_cielo = 1.0 - smoothstep(0.0, 0.10, d.z);   // factor de niebla del cielo
        cielo = mix(cielo, color_niebla(d), f_cielo);
    }

    // --- 2. Suelo continuado: rayo P(t) = ojo + t d contra el plano ----------
    //   ojo.z + t d.z = z_suelo   ->   t = (ojo.z - z_suelo) / (-d.z) = uAlturaOjo / (-d.z)
    // t > 0 solo si d.z < 0 (el rayo baja). max(-d.z, 1e-4) evita dividir por 0
    // en el horizonte (ahí t crece sin límite: el suelo queda infinitamente lejos).
    float t   = uAlturaOjo / max(-d.z, 1.0e-4);    // distancia del ojo al suelo por este rayo
    vec2  xy  = uOjoUV + t * d.xy;                 // punto del suelo visto en este píxel
    // MISMA regla que la malla: posición en el mundo / tamaño de la tesela. Hacia
    // el horizonte las (u, v) cambian muy rápido entre píxeles vecinos y el
    // mipmap usa niveles cada vez más chicos: queda el color promedio del pasto.
    // P09 (Parte 5): a LINEAL, igual que en la malla (terreno.fs).
    vec3 kd_suelo = a_lineal(texture(uTexturaSuelo, xy / uTamTesela).rgb);   // color del pasto (= kd), lineal
    // El mismo punto del suelo, pero en MUNDO (origen flotante), para el código
    // común: P = ojo + t·d. Su distancia al ojo es t (d es unitaria), la misma
    // que se usaba en el Práctico 08. Su altura es uOjo.z - uAlturaOjo (el plano).
    vec3 P_suelo = uOjo + t * d;
    // P09 (Parte 2): la LUZ, con la MISMA función y el MISMO material que la
    // malla (kd = textura, ks = 0) y la normal del plano horizontal. Como la
    // luz es direccional, en todo el plano da el MISMO resultado que en una
    // parte plana de la malla: no se ve el borde de la ventana de terreno (salvo
    // donde la malla tiene relieve justo en el borde; ahí la orientación de la
    // malla y la del plano difieren, y lo disimula la niebla).
    const vec3 N_PLANO = vec3(0.0, 0.0, 1.0);      // normal del plano horizontal (Z arriba)
    vec3 suelo = iluminar_suelo(P_suelo, N_PLANO, kd_suelo);
    suelo = aplicar_niebla(suelo, P_suelo);        // la MISMA niebla que la malla, DESPUÉS de la luz
                                                   // (P09, Parte 4: exponencial; hacia el horizonte t
                                                   // crece sin límite y f -> 1: el color de la niebla)

    // Las CUATRO texturas (tres hasta el día/noche, paso 3) se leyeron
    // siempre, ANTES de elegir: el filtrado con mipmaps compara coordenadas de
    // píxeles vecinos y dentro de un if eso no está definido. Recién ahora se
    // elige el color.
    // debajo = el rayo baja (mira por debajo del horizonte) y el ojo está por
    // encima del suelo (si no, el plano nunca se cruzaría hacia abajo).
    bool debajo = (d.z < 0.0) && (uAlturaOjo > 0.0);
    vec3 color  = (uSueloContinuado == 1 && debajo) ? suelo : cielo;   // color final (lineal)

    // P09 (Parte 5): AL FINAL, de vuelta a sRGB para la pantalla.
    FragColor = vec4(a_srgb(color), 1.0);
}
