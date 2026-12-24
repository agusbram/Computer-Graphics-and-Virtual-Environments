// -----------------------------------------------------------------------------
// Aircraft.cpp — el avión: el modelo del S-211 en la escena
//                (Prácticos 04 y 06; proyecto final, T4, Parte 2)
//
// Hasta el Práctico 09 el avión era un armado de 7 primitivas (el despiece del
// P04: nariz, fuselaje, cola, alas y empenajes; está en Practico04-Decisiones.md
// y en la historia de git). Desde el proyecto final es el modelo poligonal de
// la cátedra, leído del .obj con TinyOBJLoader (decisiones 10 y 26).
//
// Del archivo a la escena, con números (el S-211 de la cátedra):
//
//   en el ARCHIVO (unidades del modelo)       en el AVIÓN (unidades de escena)
//   ---------------------------------------------------------------------------
//   nariz en x = -1,940 (la punta)            x = 0 (la estación de la nariz)
//   cola en x = +1,948                         x = 0,931 (9,31 m, decisión 5)
//   arriba: +Y                                 arriba: +Z
//   ala derecha: -Z (z = -1,74 en la punta)    ala derecha: +Y (y = +0,417)
//   punto de referencia (-0,237; -0,19; 0)     (0,408; 0; 0)  (decisión 17)
//
// Las cuentas:
//   largo del modelo  = 1,948 - (-1,940) = 3,888
//   s                 = 0,931 / 3,888 = 0,2394 u por unidad del modelo
//   punto de ref.     = nariz + 0,438 · 3,888 = -1,940 + 1,703 = -0,237 (archivo)
//                     = 0,438 · 0,931 = 0,408 u desde la nariz (avión)
// -----------------------------------------------------------------------------

#include "core/Aircraft.h"               // la declaración de la clase que se implementa acá

#include <algorithm>                     // std::min, std::max: la caja del modelo y el ns mínimo
#include <limits>                        // std::numeric_limits: el valor inicial de la caja

#include <glm/gtc/matrix_transform.hpp>  // glm::translate, rotate, scale: la matriz local y la pose

namespace {

// El PUNTO DE REFERENCIA de la pose (el centro de gravedad), a 0,438 del largo
// desde la nariz. Lo da la cátedra: es la figura del S-211 de la guía del
// Práctico 04 ("Posición del punto de referencia para aplicar transformaciones
// de pose", 0,438·Lf). Es el mismo criterio que usaba el avión de primitivas.
constexpr float kFraccionRef = 0.438f;   // [-] fracción del largo, desde la nariz

// La ALTURA del punto de referencia, en el eje Y del ARCHIVO (decisión 17). La
// figura de la guía lo dibuja a media altura del fuselaje. Medido en el modelo,
// en la estación del punto de referencia (x = -0,237): la panza está en
// y = -0,50 y el techo de la cabina en y = +0,13; la mitad es -0,19. (Es un
// dato de ESTE archivo: con otro modelo habría que volver a medirlo.)
constexpr float kAlturaRefModelo = -0.19f;   // [unidades del modelo]

// Proyecto final, decisión 19: el MATERIAL DEL ARCHIVO (.mtl) pasado al
// Material de Phong del proyecto {kd, ks, ns}, campo por campo:
//   kd = Kd   el color difuso. Es un color elegido a ojo (sRGB): el shader lo
//             pasa a lineal (a_lineal), como cualquier kd.
//   ks = Ks   el brillo especular (una proporción de la luz: ya es lineal).
//   ns = Ns   el exponente del brillo (16 o 64 en el S-211). Se usa al menos
//             1: con 0, pow(x, 0) = 1 y TODA la cara brillaría igual.
// No se usan: Ka (el proyecto usa ka = kd, decisión 6 del P09: un "Ka 1 1 1",
// como el de acmat_1, aclararía las sombras) ni la opacidad: la cabina queda
// OPACA (decisión 21; el fuselaje está hueco debajo).
Material material_del_archivo(const MaterialOBJ& m)
{
    Material r;
    r.kd = m.kd;
    r.ks = m.ks;
    r.ns = std::max(m.ns, 1.0f);
    return r;
}

// Proyecto final, decisión 24: ¿el material es PINTURA? Los juegos de la tecla T
// cambian solo esas piezas. Regla: un material OPACO (opacidad 1) que no es
// negro. En el S-211 quedan afuera el vidrio de la cabina (acmat_2, opacidad
// 0,5) y la tobera (acmat_4, negra); son pintura acmat_0 y acmat_1 (blancos) y
// acmat_3 (gris).
bool es_material_de_pintura(const MaterialOBJ& m)
{
    const float mas_claro = std::max(m.kd.r, std::max(m.kd.g, m.kd.b));
    return m.opacidad >= 1.0f && mas_claro > 0.05f;
}

// El gris del metal de la apariencia CHAPA (sRGB, elegido a ojo: el shader lo
// pasa a lineal): el mismo del "metal gris" del P08/P09. La chapa lo tiñe.
const glm::vec3 kGrisMetal(0.56f, 0.58f, 0.61f);

}   // namespace (anónimo)

void Aircraft::init(const ModeloOBJ& modelo, float largo)
{
    // ------------------------------------------------------------------
    // 1) Las mallas a la GPU (una por pieza) y el material de cada una.
    // ------------------------------------------------------------------
    mallas_.clear();
    materiales_.clear();
    es_pintura_.clear();
    mallas_.resize(modelo.piezas.size());
    for (std::size_t i = 0; i < modelo.piezas.size(); ++i) {
        const PiezaOBJ& pieza   = modelo.piezas[i];
        const MaterialOBJ& m    = modelo.materiales[static_cast<std::size_t>(pieza.material)];
        mallas_[i].load(pieza.malla);
        materiales_.push_back(material_del_archivo(m));
        es_pintura_.push_back(es_material_de_pintura(m));   // decisión 24
    }

    // ------------------------------------------------------------------
    // 2) El LARGO del modelo: de la nariz (la x más chica del archivo) a la
    //    cola (la más grande), mirando TODAS las piezas.
    // ------------------------------------------------------------------
    float x_nariz = std::numeric_limits<float>::max();
    float x_cola  = std::numeric_limits<float>::lowest();
    for (const PiezaOBJ& pieza : modelo.piezas) {
        for (const Vertex& v : pieza.malla.vertices) {
            x_nariz = std::min(x_nariz, v.position.x);
            x_cola  = std::max(x_cola, v.position.x);
        }
    }
    const float largo_modelo = x_cola - x_nariz;   // 3,888 unidades del modelo

    // ------------------------------------------------------------------
    // 3) La matriz LOCAL: del archivo al sistema del avión (decisión 15).
    //    Mlocal = S(s) · Rx(+90°) · T(-origen). En glm lo escrito más a la
    //    derecha se aplica primero: scale, rotate y translate POST-multiplican,
    //    así que se escriben en el orden S, R, T y se aplican T, R, S:
    //      a) T(-origen): el origen del avión (la nariz, a la altura del punto
    //         de referencia) va al (0, 0, 0);
    //      b) Rx(+90°): (x, y, z) -> (x, -z, y). Lo que en el archivo era
    //         "arriba" (+Y) pasa a +Z, y el ala derecha (-Z) pasa a +Y. La
    //         nariz sigue hacia -X. Comprobación con la regla de Rx(θ):
    //         y' = y·cos θ - z·sin θ = -z;  z' = y·sin θ + z·cos θ = y.
    //      c) S(s): escala UNIFORME, el mismo factor en los tres ejes, para
    //         que el avión mida `largo` (con escala uniforme la matriz normal
    //         es la misma rotación: las normales no se deforman).
    // ------------------------------------------------------------------
    escala_ = largo / largo_modelo;                           // 0,931 / 3,888 = 0,2394
    const glm::vec3 origen(x_nariz, kAlturaRefModelo, 0.0f);  // en el archivo
    glm::mat4 m(1.0f);
    m = glm::scale(m, glm::vec3(escala_));
    m = glm::rotate(m, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    m = glm::translate(m, -origen);
    local_ = m;

    // ------------------------------------------------------------------
    // 4) El PUNTO DE REFERENCIA de la pose, en el sistema del avión: sobre el
    //    eje X (el origen ya está a su altura), a 0,438 del largo desde la
    //    nariz: 0,438 · 0,931 = 0,408 u (4,08 m).
    // ------------------------------------------------------------------
    punto_ref_ = glm::vec3(kFraccionRef * largo, 0.0f, 0.0f);
}

void Aircraft::update(const FlightData& flight)
{
    // Pose del avión a partir de los datos de vuelo (Práctico 06).
    // Los ejes y sentidos se adaptan al MODELO y a la ESCENA (Z arriba,
    // nariz -X, ala derecha +Y) — verificado por cálculo:
    //   - guiñada (psi, alrededor de la vertical Z): se niega psi para que
    //     psi>0 gire la nariz hacia la derecha (convención aeronáutica).
    //   - cabeceo (theta, alrededor del ala Y): theta>0 sube la nariz.
    //   - alabeo  (phi, alrededor del eje de la nariz -X): phi>0 baja el ala
    //     derecha.
    // El orden de composición hereda el 3-2-1 del FDM (psi -> theta -> phi):
    // en glm (post-multiplica) eso es Rz * Ry * Rx_nala, con la de más a la
    // derecha aplicada primero.
    glm::mat4 pose = glm::mat4(1.0f);
    pose = glm::translate(pose, flight.position);
    pose = glm::rotate(pose, -flight.psi,   glm::vec3(0.0f, 0.0f, 1.0f)); // guiñada
    pose = glm::rotate(pose,  flight.theta, glm::vec3(0.0f, 1.0f, 0.0f)); // cabeceo
    pose = glm::rotate(pose,  flight.phi,   glm::vec3(-1.0f, 0.0f, 0.0f)); // alabeo

    // El FDM da la posición del centro de gravedad: se lo hace coincidir con
    // el punto de referencia del avión (punto_ref_) para que la rotación sea
    // alrededor de él (mismo T(-ref) del Práctico 04).
    pose = glm::translate(pose, -punto_ref_);
    pose_ = pose;
}

void Aircraft::collect(std::vector<RenderItem>& items) const
{
    // Un RenderItem por pieza (5 en el S-211), con la transformación ya
    // compuesta. collect NO dibuja: solo describe QUÉ dibujar; el draw call
    // vive en main (dibujar_items). Todas las piezas comparten la matriz local
    // (decisión 2 de este módulo): el producto se hace una sola vez.
    const glm::mat4 modelo = pose_ * local_;
    for (std::size_t i = 0; i < mallas_.size(); ++i) {
        RenderItem item;
        item.mesh  = &mallas_[i];
        item.model = modelo;
        // Por omisión, el material del archivo (decisión 19), sin textura. Es
        // la apariencia Original y, en los demás juegos, la de las piezas que NO
        // son pintura (el vidrio y la tobera, decisión 24).
        item.material = materiales_[i];
        item.textura  = nullptr;
        const bool pintura = es_pintura_[i];
        switch (apariencia_) {
            case AparienciaAvion::Original:
                break;
            case AparienciaAvion::Camuflaje:
                // La pintura está EN la textura (kd blanco, como en el P08) y se
                // lee con las (u, v) del modelo. Escala 1: el modelo despliega
                // TODO el avión en una sola copia de la imagen. Pintura MATE
                // (ks 0,10, ns 8, como el camuflaje del P09).
                if (pintura) {
                    item.material = Material{glm::vec3(1.0f), glm::vec3(0.10f), 8.0f};
                    item.textura  = textura_;
                    item.escala_uv = glm::vec2(1.0f);
                }
                break;
            case AparienciaAvion::Chapa:
                // Como el "metal gris" del P08, la chapa TIÑE
                // el gris del metal; el gris se divide por el brillo medio de la
                // chapa para que, en promedio, la pieza conserve su gris. Escala 3:
                // una copia de la chapa cada ~3 m del avión (el despliegue entero
                // mide ~9 m), como en el P08.
                if (pintura) {
                    const float brillo = (textura_ != nullptr) ? textura_->brillo_medio() : 1.0f;
                    item.material  = Material{kGrisMetal / brillo, glm::vec3(0.60f), 64.0f};
                    item.textura   = textura_;
                    item.escala_uv = glm::vec2(3.0f);
                }
                break;
            case AparienciaAvion::PruebaUV:
                // Verificación de las (u, v) del MODELO (P08, Parte 3): la imagen
                // de prueba TAL CUAL (kd blanco, sin brillo) y una sola copia
                // (escala 1): cada parte del avión muestra el pedazo de la imagen
                // que le tocó en el archivo.
                item.material.kd = glm::vec3(1.0f);
                item.material.ks = glm::vec3(0.0f);
                item.material.ns = 1.0f;
                item.textura     = textura_;
                item.escala_uv   = glm::vec2(1.0f);
                break;
        }
        items.push_back(item);
    }
}

void Aircraft::set_apariencia(AparienciaAvion modo, const Texture* textura)
{
    apariencia_ = modo;
    textura_ = textura;
}
