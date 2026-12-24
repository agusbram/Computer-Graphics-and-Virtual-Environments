// -----------------------------------------------------------------------------
// LectorOBJ.cpp — implementación (C++ puro, sin OpenGL)
//
// Lo que devuelve TinyOBJLoader (tinyobj::ObjReader) y cómo se usa acá:
//   - GetAttrib(): tres listas PLANAS de números, compartidas por todo el modelo:
//       vertices  = x0 y0 z0 x1 y1 z1 ...   (el vértice i está en 3·i, 3·i+1, 3·i+2)
//       normals   = igual, con las normales (vn)
//       texcoords = u0 v0 u1 v1 ...         (la coordenada i está en 2·i, 2·i+1)
//   - GetShapes(): las piezas del archivo (el S-211 tiene una: "g0"). Cada una
//     tiene su malla (mesh): por cada TRIÁNGULO, tres esquinas (indices), y cada
//     esquina dice qué vértice, qué normal y qué (u, v) usa: {vertex_index,
//     normal_index, texcoord_index} (-1 si el archivo no lo trae). También dice
//     el material de cada triángulo (material_ids; -1 si no tiene).
//   - GetMaterials(): los materiales del .mtl (diffuse, specular, shininess,
//     dissolve).
//
// Ejemplo con la primera cara del S-211, "f 1/1/1 2/2/2 3/3/3" (los índices del
// archivo empiezan en 1; TinyOBJLoader los guarda desde 0): la esquina 0 usa el
// vértice 0, la normal 0 y la coordenada 0.
// -----------------------------------------------------------------------------

#include "infraestructura/LectorOBJ.h"  // la declaración de leer_obj y leer_obj_de_texto

#include <iostream>    // std::cerr: los avisos de TinyOBJLoader
#include <map>         // std::map: juntar esquinas iguales y ordenar las piezas por material
#include <stdexcept>   // std::runtime_error: los errores de lectura
#include <tuple>       // std::tuple: la clave de una esquina
#include <utility>     // std::move

#include <glm/glm.hpp> // glm::vec3/vec2: posición, normal y (u, v); cross y normalize

// -----------------------------------------------------------------------------
// TinyOBJLoader (decisión 26): biblioteca de UN SOLO encabezado, como
// stb_image. El #define TINYOBJLOADER_IMPLEMENTATION hace que el encabezado
// incluya también el CÓDIGO de sus funciones: tiene que estar en UN SOLO .cpp
// de todo el proyecto (si estuviera en dos, el linkeador vería las funciones
// repetidas). Los pragmas silencian el único aviso que da con -Wall -Wextra
// (funciones suyas que no se usan): es código externo, no lo modificamos.
// -----------------------------------------------------------------------------
#define TINYOBJLOADER_IMPLEMENTATION
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "tiny_obj_loader.h"   // tinyobj::ObjReader: lee el .obj y el .mtl y triangula
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace {

// La clave de una esquina: (vértice, normal, coordenada, lado). Dos esquinas
// comparten vértice de la malla si coinciden en las cuatro (la regla de la tupla
// del Práctico 03, MeshData.h). `lado` es +1 para la cara del archivo y -1 para
// su copia al revés (decisión 27), que tiene la normal opuesta.
using ClaveEsquina = std::tuple<int, int, int, int>;

// Una pieza en armado: la pieza y el número que ya tiene cada esquina.
struct Armado {
    PiezaOBJ                             pieza;
    std::map<ClaveEsquina, unsigned int> indice_de;
};

// Lee el vértice, la normal o la coordenada `i` de una lista plana de
// TinyOBJLoader (ver el comentario de arriba).
glm::vec3 tres(const std::vector<tinyobj::real_t>& lista, int i)
{
    const std::size_t k = 3U * static_cast<std::size_t>(i);
    return {lista[k], lista[k + 1], lista[k + 2]};
}
glm::vec2 dos(const std::vector<tinyobj::real_t>& lista, int i)
{
    const std::size_t k = 2U * static_cast<std::size_t>(i);
    return {lista[k], lista[k + 1]};
}

// Agrega una esquina a la pieza (o reusa la que ya estaba) y devuelve su número.
unsigned int agregar_esquina(Armado& armado, const ClaveEsquina& clave,
                             const glm::vec3& posicion, const glm::vec3& normal,
                             const glm::vec2& uv)
{
    const auto it = armado.indice_de.find(clave);
    if (it != armado.indice_de.end()) {
        return it->second;   // ya estaba: se comparte
    }
    const unsigned int indice = static_cast<unsigned int>(armado.pieza.malla.vertices.size());
    Vertex v;
    v.position   = posicion;
    v.normal     = normal;
    v.tex_coords = uv;
    armado.pieza.malla.vertices.push_back(v);
    armado.indice_de.emplace(clave, indice);
    return indice;
}

// Convierte lo que leyó TinyOBJLoader en el ModeloOBJ del proyecto.
//   origen: para los mensajes de error (el archivo, o "texto de prueba").
ModeloOBJ convertir(const tinyobj::ObjReader& lector, const std::string& origen)
{
    const tinyobj::attrib_t& a = lector.GetAttrib();
    const int cant_vertices    = static_cast<int>(a.vertices.size() / 3U);
    const int cant_normales    = static_cast<int>(a.normals.size() / 3U);
    const int cant_coordenadas = static_cast<int>(a.texcoords.size() / 2U);

    ModeloOBJ modelo;

    // 1) Los materiales del .mtl, en orden. Los nombres de los campos son los
    //    de TinyOBJLoader: diffuse = Kd, specular = Ks, shininess = Ns y
    //    dissolve = d (si el .mtl trae "Tr", la biblioteca guarda 1 - Tr).
    for (const tinyobj::material_t& m : lector.GetMaterials()) {
        MaterialOBJ mat;
        mat.nombre   = m.name;
        mat.kd       = glm::vec3(m.diffuse[0], m.diffuse[1], m.diffuse[2]);
        mat.ks       = glm::vec3(m.specular[0], m.specular[1], m.specular[2]);
        mat.ns       = m.shininess;
        mat.opacidad = m.dissolve;
        modelo.materiales.push_back(mat);
    }
    // Una cara sin material (sin "usemtl", o con un nombre que no está en el
    // .mtl) usa uno blanco que se agrega al final, solo si hace falta.
    int sin_material = -1;

    // 2) Los triángulos de cada pieza del archivo, repartidos por material.
    std::map<int, Armado> armados;   // ordenado: las piezas salen en el orden de los materiales
    for (const tinyobj::shape_t& forma : lector.GetShapes()) {
        modelo.lineas_ignoradas += static_cast<int>(forma.lines.num_line_vertices.size());
        const tinyobj::mesh_t& malla = forma.mesh;
        std::size_t base = 0;   // dónde empiezan las esquinas de la cara f en malla.indices
        for (std::size_t f = 0; f < malla.num_face_vertices.size(); ++f) {
            const std::size_t lados = malla.num_face_vertices[f];   // 3: ya triangulado
            if (lados != 3U) {
                base += lados;   // (no pasa: se pide triangular)
                continue;
            }

            // 2a) El material del triángulo.
            int mat = malla.material_ids[f];
            if (mat < 0 || mat >= static_cast<int>(modelo.materiales.size())) {
                if (sin_material < 0) {
                    sin_material = static_cast<int>(modelo.materiales.size());
                    MaterialOBJ blanco;
                    blanco.nombre = "(sin material)";
                    modelo.materiales.push_back(blanco);
                }
                mat = sin_material;
            }

            // 2b) Las tres esquinas: posición, normal y (u, v). Se validan los
            //     índices: TinyOBJLoader solo AVISA si están fuera de rango.
            tinyobj::index_t ix[3];
            glm::vec3 P[3], N[3];
            glm::vec2 UV[3];
            bool sin_normal = false;
            for (int k = 0; k < 3; ++k) {
                ix[k] = malla.indices[base + static_cast<std::size_t>(k)];
                if (ix[k].vertex_index < 0 || ix[k].vertex_index >= cant_vertices ||
                    ix[k].normal_index >= cant_normales || ix[k].texcoord_index >= cant_coordenadas) {
                    throw std::runtime_error("LectorOBJ: " + origen + ": la cara " + std::to_string(f + 1) +
                                             " usa un índice fuera de rango");
                }
                P[k]  = tres(a.vertices, ix[k].vertex_index);
                UV[k] = (ix[k].texcoord_index >= 0) ? dos(a.texcoords, ix[k].texcoord_index) : glm::vec2(0.0f);
                if (ix[k].normal_index >= 0) {
                    N[k] = tres(a.normals, ix[k].normal_index);
                } else {
                    sin_normal = true;
                }
            }
            // Sin "vn" (el S-211 las trae todas): la normal de la CARA, por el
            // producto cruz de dos lados, (P1 - P0) × (P2 - P0), que apunta hacia
            // donde el triángulo se ve antihorario.
            if (sin_normal) {
                const glm::vec3 g = glm::cross(P[1] - P[0], P[2] - P[0]);
                const glm::vec3 n = (glm::length(g) > 0.0f) ? glm::normalize(g) : glm::vec3(0.0f, 0.0f, 1.0f);
                for (int k = 0; k < 3; ++k) {
                    if (ix[k].normal_index < 0) {
                        N[k] = n;
                    }
                }
                ++modelo.normales_calculadas;
            }
            base += 3U;
            ++modelo.triangulos_archivo;

            // 2c) A la pieza de su material. La clave de la normal calculada
            //     lleva la cara (-2 - f), así no se comparte con la de otra cara.
            Armado& armado        = armados[mat];
            armado.pieza.material = mat;
            std::vector<unsigned int>& indices = armado.pieza.malla.indices;
            const auto esquina = [&](int k, int lado) {
                const int clave_normal = (ix[k].normal_index >= 0) ? ix[k].normal_index
                                                                   : -2 - static_cast<int>(f);
                const ClaveEsquina clave{ix[k].vertex_index, clave_normal, ix[k].texcoord_index, lado};
                return agregar_esquina(armado, clave, P[k], N[k] * static_cast<float>(lado), UV[k]);
            };
            indices.push_back(esquina(0, +1));
            indices.push_back(esquina(1, +1));
            indices.push_back(esquina(2, +1));
            ++modelo.triangulos;

            // 2d) DOS CARAS (decisión 27): el .obj no dice qué caras se ven de
            //     los dos lados (el .ac marcaba 320: los alerones, la tobera, las
            //     tomas de aire...). Entonces TODAS se cargan dos veces: la del
            //     archivo y una copia con el giro al revés (0, 2, 1) y la normal
            //     opuesta. Con el recorte de caras traseras prendido, desde cada
            //     lado se ve una de las dos, iluminada de su lado. MENOS EL
            //     VIDRIO (opacidad < 1): desde la cabina (T6) tiene que seguir
            //     sin dibujarse, para ver hacia afuera (decisión 21).
            if (modelo.materiales[static_cast<std::size_t>(mat)].opacidad >= 1.0f) {
                indices.push_back(esquina(0, -1));
                indices.push_back(esquina(2, -1));
                indices.push_back(esquina(1, -1));
                ++modelo.triangulos;
            }
        }
    }

    if (modelo.triangulos_archivo == 0) {
        throw std::runtime_error("LectorOBJ: " + origen + ": el modelo no tiene ninguna cara");
    }
    for (auto& par : armados) {
        modelo.piezas.push_back(std::move(par.second.pieza));
    }
    return modelo;
}

// La configuración de TinyOBJLoader que se usa siempre: triangular (los
// polígonos de 4 a 7 lados del S-211) y sin colores por vértice.
tinyobj::ObjReaderConfig configuracion()
{
    tinyobj::ObjReaderConfig c;
    c.triangulate  = true;
    c.vertex_color = false;
    return c;
}

// Los avisos de la biblioteca (por ejemplo, un material que no está en el
// .mtl) se muestran por consola: no cortan la carga.
void mostrar_avisos(const tinyobj::ObjReader& lector, const std::string& origen)
{
    if (!lector.Warning().empty()) {
        std::cerr << "[LectorOBJ] aviso (" << origen << "): " << lector.Warning() << std::endl;
    }
}

}   // namespace (anónimo)

ModeloOBJ leer_obj(const std::string& archivo)
{
    tinyobj::ObjReader lector;
    if (!lector.ParseFromFile(archivo, configuracion())) {
        throw std::runtime_error("LectorOBJ: no se pudo leer '" + archivo + "': " + lector.Error());
    }
    mostrar_avisos(lector, archivo);
    return convertir(lector, archivo);
}

ModeloOBJ leer_obj_de_texto(const std::string& obj, const std::string& mtl)
{
    tinyobj::ObjReader lector;
    if (!lector.ParseFromString(obj, mtl, configuracion())) {
        throw std::runtime_error("LectorOBJ: no se pudo leer el texto de prueba: " + lector.Error());
    }
    mostrar_avisos(lector, "texto de prueba");
    return convertir(lector, "texto de prueba");
}
