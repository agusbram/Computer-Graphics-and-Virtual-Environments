// -----------------------------------------------------------------------------
// Aircraft.h — el avión de la escena (Prácticos 04 y 06; proyecto final, T4)
//
// Proyecto final (T4, Parte 2): el avión es el MODELO POLIGONAL DEL S-211 que da
// la cátedra (assets/models/s211/s211-v3.obj + .mtl). Lo lee LectorOBJ (con
// TinyOBJLoader) y lo carga el ResourceManager (decisiones 11 y 26); este módulo
// lo recibe YA LEÍDO (ModeloOBJ), sube sus mallas a la GPU y lo ubica en la
// escena. El avión de primitivas del Práctico 04 se reemplazó (decisión 10).
//
// Es lo que el P04 dejó preparado: "el día del .obj solo cambia init()". La
// pose (update) y collect() son los mismos de antes; lo nuevo está en init().
//
// Sistema de referencia del AVIÓN (decisión 1 del P04, el mismo de siempre):
//   - X+ hacia la cola (hacia atrás), Y+ hacia el ala derecha, Z+ hacia arriba
//     (mano derecha, convención aeronáutica de la clase);
//   - el origen, en la estación de la NARIZ (x = 0) y a la altura del punto de
//     referencia: el eje X pasa por el centro de gravedad (proyecto final,
//     decisión 17). La punta de la nariz del S-211 queda 0,06 u más abajo.
//
// El ARCHIVO usa otros ejes (nariz hacia -X, arriba +Y, ala derecha hacia -Z)
// y otras unidades (1 unidad del modelo ≈ 2,4 m). El paso del archivo al avión
// es UNA matriz local, la misma para todas las piezas (decisión 15):
//   Mlocal = S(s) · Rx(+90°) · T(-origen)
//   - T(-origen): lleva el origen del avión (la nariz, a la altura del punto de
//     referencia) al (0, 0, 0) del archivo;
//   - Rx(+90°): gira los ejes del archivo a los del avión, (x, y, z) -> (x, -z, y).
//     Es una ROTACIÓN (sin espejo): el giro antihorario de las caras se conserva
//     y el recorte de caras traseras sigue funcionando;
//   - S(s): la escala, uniforme, para que el avión mida su largo REAL (decisión
//     5): s = 0,931 u / 3,888 unidades del modelo = 0,2394.
//
// Dos niveles de jerarquía (decisión 2 del P04):
//   Mlocal : FIJA, ubica el modelo dentro del sistema del avión; se arma una
//            sola vez en init().
//   Mpose  : posición + orientación del avión en el mundo; se recalcula en cada
//            cuadro en update().
//   Mmundo(pieza) = Mpose * Mlocal   ->  lo compone collect().
//
// Decisiones de diseño:
//   1. UNA PIEZA POR MATERIAL: 5 en el S-211 (el .obj es una sola pieza; se
//      separa por material: la pintura en 3, el vidrio y la tobera). Cada
//      pieza es una malla con su material.
//   2. Todas las piezas comparten la MISMA matriz local (el modelo ya viene
//      armado en el archivo); por eso no hay escalados por pieza.
//   3. update() no toca piezas ni la matriz local: solo arma pose_ (desde el
//      Práctico 06, con un FlightData: posición de escena + actitud del FDM,
//      ya pasados por to_world).
//   4. collect() entrega RenderItems listos para dibujar: el resto del
//      programa no necesita saber cuántas piezas hay ni cómo están armadas.
// -----------------------------------------------------------------------------

#pragma once

#include <cstddef>            // std::size_t: la cantidad de piezas
#include <vector>             // std::vector: las mallas y los materiales de las piezas

#include <glm/glm.hpp>        // glm::mat4, vec3: la matriz local, la pose y el punto de referencia

#include "datos/FlightData.h"         // FlightData: posición y actitud del avión (update)
#include "datos/Material.h"           // Material: kd, ks y ns de cada pieza (P09)
#include "infraestructura/Mesh.h"     // Mesh: las mallas de las piezas, en la GPU
#include "datos/ModeloOBJ.h"          // ModeloOBJ: el modelo leído del .obj (proyecto final)
#include "datos/RenderItem.h"         // RenderItem: lo que collect() entrega para dibujar
#include "infraestructura/Texture.h"  // Texture: la imagen de prueba de la tecla U (puntero, no es dueño)

// Cómo se pinta el avión: las apariencias de la tecla T (proyecto final,
// Parte 4; decisiones 22, 24 y 25) y la imagen de prueba de la tecla U.
// Camuflaje y chapa cambian SOLO LA PINTURA (decisión 24): el vidrio de la
// cabina y la tobera negra quedan siempre con el material del archivo.
// (Se probaron también un mate militar gris, un metal liso y colores por
// material, y se sacaron: decisión 25.)
enum class AparienciaAvion {
    Original,    // los materiales del .mtl: kd = Kd, ks = Ks, ns = Ns (decisión 19)
    Camuflaje,   // la textura de camuflaje con las (u, v) del modelo, pintura mate
    Chapa,       // el metal gris teñido por la chapa, con las (u, v) del modelo
    PruebaUV,    // la imagen de prueba tal cual, con las (u, v) del modelo (P08, Parte 3)
};

class Aircraft {
public:
    // Sube a la GPU las mallas del modelo (una por pieza) y arma la matriz
    // local y el punto de referencia UNA sola vez. No llamar por cuadro.
    //   modelo : el S-211 ya leído (ResourceManager::load_model_obj), en los ejes
    //            y las unidades del archivo
    //   largo  : cuánto tiene que medir el avión, de la nariz a la cola
    //            [unidades de escena] (el real: 9,31 m = 0,931 u, decisión 5)
    void init(const ModeloOBJ& modelo, float largo);

    // Recalcula SOLO la pose a partir de los datos de vuelo (posición en la
    // ESCENA + actitud phi/theta/psi del FDM, ya pasados por to_world).
    void update(const FlightData& flight);

    // Agrega a items un RenderItem por pieza, con la transformación ya
    // compuesta (pose * local) y lista para dibujar, y el material de la pieza
    // (o el de la imagen de prueba).
    void collect(std::vector<RenderItem>& items) const;

    // Cómo se pinta el avión (ver AparienciaAvion). La textura NO es propia (la
    // posee main): solo se guarda el puntero. Camuflaje, Chapa y PruebaUV la
    // necesitan; las demás apariencias, no (puede ir nullptr).
    void set_apariencia(AparienciaAvion modo, const Texture* textura);

    // Datos para el informe del arranque.
    std::size_t piezas() const { return mallas_.size(); }   // 5 en el S-211 (una por material)
    float       escala() const { return escala_; }          // s: unidades de escena por unidad del modelo

private:
    std::vector<Mesh>      mallas_;       // una malla por pieza (una por material), en la GPU
    std::vector<Material>  materiales_;   // el material del archivo de cada pieza (decisión 19)
    std::vector<bool>      es_pintura_;   // ¿la pieza es pintura? (decisión 24: los juegos solo cambian esas)
    glm::mat4              local_ {1.0f}; // Mlocal: del archivo al sistema del avión (la misma para todas)
    float                  escala_ = 1.0f;// s de Mlocal [u por unidad del modelo]
    AparienciaAvion        apariencia_ {AparienciaAvion::Original};
    const Texture*         textura_ {nullptr};  // la imagen de prueba (no propia)
    glm::mat4              pose_ {1.0f};
    glm::vec3              punto_ref_ {0.0f};   // el centro de gravedad, en el sistema del avión
};
