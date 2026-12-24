// -----------------------------------------------------------------------------
// ModeloOBJ.h — un modelo Wavefront OBJ ya leído y listo para subir a la GPU
//               (proyecto final, T4: el modelo del S-211; decisiones 11 y 26 a 28)
//
// Es un tipo de SOLO DATOS (como MeshData o ShaderSource): no sabe de OpenGL ni
// de archivos. Lo llena LectorOBJ (con la biblioteca TinyOBJLoader) y lo guarda
// el ResourceManager en su caché. Lo usa Aircraft: sube cada malla a la GPU
// (Mesh) y le pone a cada pieza su material.
//
// QUÉ TRAE UN ARCHIVO OBJ (texto) Y SU .MTL:
//   - el .obj: los vértices (v x y z), las coordenadas de textura (vt u v), las
//     NORMALES (vn x y z) y las caras (f v/vt/vn ...), agrupadas por material
//     (usemtl nombre). El S-211: 2877 vértices, 11 060 normales y 2855 caras
//     de 3 a 7 lados, en una sola pieza.
//   - el .mtl: los materiales por nombre (Kd difuso, Ks especular, Ns brillo,
//     Tr o d la transparencia). El S-211: 5 materiales.
//
// CÓMO QUEDA ACÁ:
//   - `materiales`: los del .mtl, en el mismo orden (acmat_0 a acmat_4).
//   - `piezas`: UNA por material (el OBJ del S-211 es una sola pieza, así que
//     se separa por material). Cada pieza se dibuja con UN material, como los
//     RenderItem del Práctico 04.
//   - Las posiciones quedan en los ejes del ARCHIVO (en el S-211: nariz hacia
//     -X, arriba +Y, ala derecha hacia -Z) y en sus unidades. El cambio de ejes
//     y la escala son de Aircraft.
// -----------------------------------------------------------------------------

#pragma once

#include <string>        // std::string: los nombres de los materiales
#include <vector>        // std::vector: las listas de materiales y de piezas

#include <glm/glm.hpp>   // glm::vec3: los colores de los materiales

#include "core/MeshData.h"   // MeshData: la malla de cada pieza (posición, normal y (u, v))

// Un material del .mtl. Qué campo del .mtl es cada uno:
struct MaterialOBJ {
    std::string nombre;              // newmtl (ej.: "acmat_2")
    glm::vec3   kd {1.0f};           // Kd: color DIFUSO (el kd de Phong)
    glm::vec3   ks {0.0f};           // Ks: color ESPECULAR (el ks de Phong)
    float       ns       = 1.0f;     // Ns: exponente del brillo (el ns de Phong)
    float       opacidad = 1.0f;     // d (o 1 - Tr): 1 = opaco; el vidrio del S-211, 0,5
};

// Una pieza del modelo: los triángulos que usan UN material.
struct PiezaOBJ {
    int      material = 0;   // índice en ModeloOBJ::materiales
    MeshData malla;          // triángulos con índices; normal y (u, v) por vértice
};

// El modelo completo y los números de la lectura (los usa el test y el informe
// que se imprime al arrancar).
struct ModeloOBJ {
    std::vector<MaterialOBJ> materiales;   // en el orden del .mtl
    std::vector<PiezaOBJ>    piezas;       // una por material, en el orden de los materiales

    int triangulos_archivo  = 0;   // triángulos del archivo (TinyOBJLoader ya cortó los polígonos)
    int triangulos          = 0;   // triángulos de salida, contando las copias de dos caras (decisión 27)
    int lineas_ignoradas    = 0;   // líneas del archivo ("l"): no son caras, no se dibujan
    int normales_calculadas = 0;   // triángulos sin "vn" en el archivo: se usa la normal de la cara
};
