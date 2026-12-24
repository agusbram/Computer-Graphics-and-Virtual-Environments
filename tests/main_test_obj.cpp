// -----------------------------------------------------------------------------
// main_test_obj.cpp — prueba del LECTOR OBJ (proyecto final, T4: el S-211;
//                     decisiones 11 y 26 a 28)
//
// Verifica sin ventana (LectorOBJ y el ResourceManager no usan OpenGL):
//   1. Un modelo CHICO escrito acá (un cuadrado de pintura y un triángulo de
//      vidrio): los materiales del .mtl, una pieza por material, las normales
//      y las (u, v) del archivo, la línea ignorada y la COPIA AL REVÉS de las
//      caras opacas (decisión 27): sí en la pintura, no en el vidrio.
//   2. Un triángulo SIN material ni normales: el material blanco de reserva y la
//      normal calculada con el producto cruz.
//   3. Los ERRORES: un índice fuera de rango, un modelo sin caras y un archivo
//      que no existe.
//   4. El S-211 REAL (assets/models/s211/s211-v3.obj + .mtl) por el
//      ResourceManager: los 5 materiales, las 5 piezas con sus triángulos
//      (5310 del archivo, 10 242 con las copias), la caja del modelo, las
//      normales unitarias, las copias al revés y el caché.
// Los números esperados del S-211 salen de un programa aparte (que usa
// TinyOBJLoader directo, sin este lector).
//
// Compilar y correr (desde la raíz del proyecto; es UNA sola línea):
//   g++ -std=c++17 -Wall -Wextra -I./src -I./third_party/stb -I./third_party/tinyobjloader src/infraestructura/ResourceManager.cpp src/infraestructura/LectorOBJ.cpp tests/main_test_obj.cpp -o build/test_obj && ./build/test_obj
// -----------------------------------------------------------------------------

#include <cmath>       // std::fabs
#include <cstdlib>     // EXIT_SUCCESS, EXIT_FAILURE
#include <iostream>    // std::cout
#include <stdexcept>   // std::runtime_error
#include <string>      // std::string
#include <vector>      // std::vector

#include <glm/glm.hpp> // glm::vec3, cross, dot, length, normalize

#include "infraestructura/LectorOBJ.h"        // leer_obj_de_texto, leer_obj
#include "infraestructura/ResourceManager.h"  // load_model_obj / get_model_obj (el S-211 real)

static int fallas = 0;

static void verificar(bool ok, const std::string& texto)
{
    std::cout << (ok ? "  [OK]   " : "  [FALLA] ") << texto << std::endl;
    if (!ok) {
        ++fallas;
    }
}

static bool cerca(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static bool cerca(const glm::vec3& a, const glm::vec3& b, float tol) { return glm::length(a - b) <= tol; }

static std::size_t triangulos(const MeshData& m) { return m.indices.size() / 3U; }

// Normal GEOMÉTRICA del triángulo t: (b - a) × (c - a). Apunta hacia el lado
// desde el que el triángulo se ve antihorario (el que el recorte deja ver).
static glm::vec3 normal_geometrica(const MeshData& m, std::size_t t)
{
    const glm::vec3& a = m.vertices[m.indices[3 * t + 0]].position;
    const glm::vec3& b = m.vertices[m.indices[3 * t + 1]].position;
    const glm::vec3& c = m.vertices[m.indices[3 * t + 2]].position;
    return glm::cross(b - a, c - a);
}

// ¿Leer el texto lanza un error que contiene `debe_decir`?
static bool lanza(const std::string& obj, const std::string& debe_decir)
{
    try {
        leer_obj_de_texto(obj, "");
    } catch (const std::runtime_error& e) {
        const bool ok = std::string(e.what()).find(debe_decir) != std::string::npos;
        if (!ok) {
            std::cout << "           (el mensaje fue: " << e.what() << ")" << std::endl;
        }
        return ok;
    }
    return false;
}

// -----------------------------------------------------------------------------
// 1. Un modelo chico: pintura y vidrio
// -----------------------------------------------------------------------------
static void prueba_chica()
{
    std::cout << "\n1. Un cuadrado de pintura y un triangulo de vidrio" << std::endl;
    // El .mtl: "d 1" es opaco; "Tr 0.5" es la transparencia (TinyOBJLoader
    // guarda d = 1 - Tr = 0,5), como el vidrio del S-211.
    const std::string mtl =
        "newmtl pintura\nKd 1 0 0\nKs 0.5 0.5 0.5\nNs 32\nd 1\n"
        "newmtl vidrio\nKd 0 0 1\nKs 1 1 1\nNs 64\nTr 0.5\n";
    // El .obj: la línea mtllib hace falta para que se lea el .mtl. El cuadrado
    // (4 lados) gira antihorario visto desde +Z; TinyOBJLoader lo corta en 2
    // triángulos. La línea "l" no es una cara.
    const std::string obj =
        "mtllib prueba.mtl\n"
        "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nv 0 0 1\n"
        "vn 0 0 1\n"
        "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n"
        "usemtl pintura\nf 1/1/1 2/2/1 3/3/1 4/4/1\n"
        "usemtl vidrio\nf 1/1/1 2/2/1 5/1/1\n"
        "l 1 3\n";
    const ModeloOBJ m = leer_obj_de_texto(obj, mtl);

    verificar(m.materiales.size() == 2U && m.materiales[0].nombre == "pintura" &&
              cerca(m.materiales[0].kd, glm::vec3(1, 0, 0), 0.0f) && cerca(m.materiales[0].ks, glm::vec3(0.5f), 0.0f) &&
              cerca(m.materiales[0].ns, 32.0f, 0.0f) && cerca(m.materiales[0].opacidad, 1.0f, 0.0f),
              "el material \"pintura\": Kd (1, 0, 0), Ks 0,5, Ns 32, opaco");
    verificar(m.materiales.size() == 2U && cerca(m.materiales[1].opacidad, 0.5f, 1e-6f),
              "el material \"vidrio\": Tr 0,5 -> opacidad 0,5");
    verificar(m.piezas.size() == 2U && m.piezas[0].material == 0 && m.piezas[1].material == 1,
              "2 piezas, una por material, en el orden del .mtl");
    verificar(m.triangulos_archivo == 3 && m.triangulos == 5 && m.lineas_ignoradas == 1,
              "3 triángulos del archivo (el cuadrado da 2), 5 con la copia de la pintura, 1 línea ignorada");
    if (m.piezas.size() != 2U) {
        return;
    }
    const MeshData& pintura = m.piezas[0].malla;
    const MeshData& vidrio  = m.piezas[1].malla;
    verificar(triangulos(pintura) == 4U && pintura.vertices.size() == 8U,
              "la pintura: 4 triángulos (2 + 2 copias) y 8 vértices (la copia no comparte: otra normal)");
    // El lector pone cada copia JUSTO DESPUÉS de su triángulo: los pares
    // (0, 2) son las caras del archivo y los impares (1, 3), sus copias.
    bool adelante = true, atras = true;
    for (std::size_t t = 0; t < triangulos(pintura); ++t) {
        const bool es_copia = (t % 2U) == 1U;
        const glm::vec3 g = glm::normalize(normal_geometrica(pintura, t));
        const glm::vec3 esperado = es_copia ? glm::vec3(0, 0, -1) : glm::vec3(0, 0, 1);
        bool ok = cerca(g, esperado, 1e-6f);
        for (std::size_t k = 0; k < 3U; ++k) {
            ok = ok && cerca(pintura.vertices[pintura.indices[3 * t + k]].normal, esperado, 1e-6f);
        }
        if (es_copia) {
            atras = atras && ok;
        } else {
            adelante = adelante && ok;
        }
    }
    verificar(adelante, "las caras del archivo giran hacia +Z y llevan la normal del archivo (0, 0, 1)");
    verificar(atras, "las copias giran al revés (-Z) y llevan la normal opuesta: con el recorte, se ve una desde cada lado");
    bool uv = true;
    for (const Vertex& v : pintura.vertices) {
        uv = uv && cerca(v.tex_coords.x, v.position.x, 0.0f) && cerca(v.tex_coords.y, v.position.y, 0.0f);
    }
    verificar(uv, "las (u, v) del archivo se conservan (en este cuadrado, (u, v) = (x, y))");
    verificar(triangulos(vidrio) == 1U, "el vidrio (opacidad 0,5) NO se duplica: 1 triángulo (decisión 27)");
}

// -----------------------------------------------------------------------------
// 2. Sin material ni normales
// -----------------------------------------------------------------------------
static void prueba_sin_normales()
{
    std::cout << "\n2. Un triangulo sin material ni normales" << std::endl;
    const ModeloOBJ m = leer_obj_de_texto("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", "");
    verificar(m.materiales.size() == 1U && m.materiales[0].nombre == "(sin material)" &&
              cerca(m.materiales[0].opacidad, 1.0f, 0.0f),
              "usa el material blanco de reserva, \"(sin material)\", opaco");
    verificar(m.normales_calculadas == 1 && m.triangulos == 2,
              "1 triángulo sin normales: se calcula la de la cara; se duplica (opaco): 2 triángulos");
    if (!m.piezas.empty() && !m.piezas[0].malla.vertices.empty()) {
        verificar(cerca(m.piezas[0].malla.vertices[0].normal, glm::vec3(0, 0, 1), 1e-6f),
                  "la normal calculada es (0, 0, 1): (P1 - P0) × (P2 - P0) = (1, 0, 0) × (0, 1, 0)");
    }
}

// -----------------------------------------------------------------------------
// 3. Los errores
// -----------------------------------------------------------------------------
static void prueba_errores()
{
    std::cout << "\n3. Los errores" << std::endl;
    verificar(lanza("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 9\n", "fuera de rango"),
              "una cara con el vértice 9 en un modelo de 3: \"fuera de rango\" (TinyOBJLoader solo avisaba)");
    verificar(lanza("", "ninguna cara"), "un modelo vacío: \"no tiene ninguna cara\"");
    bool lanzo = false;
    try {
        leer_obj("assets/models/no-existe.obj");
    } catch (const std::runtime_error&) {
        lanzo = true;
    }
    verificar(lanzo, "un archivo que no existe lanza un error");
}

// -----------------------------------------------------------------------------
// 4. El S-211 real
// -----------------------------------------------------------------------------
static void prueba_s211()
{
    std::cout << "\n4. El S-211 real (assets/models/s211/s211-v3.obj + .mtl)" << std::endl;
    ResourceManager rm("./assets");
    const ModeloOBJ& m = rm.load_model_obj("s211", "models/s211/s211-v3.obj");

    // Los materiales.
    verificar(m.materiales.size() == 5U, "5 materiales (acmat_0 a acmat_4)");
    if (m.materiales.size() == 5U) {
        verificar(m.materiales[2].nombre == "acmat_2" && cerca(m.materiales[2].opacidad, 0.5f, 1e-6f) &&
                  cerca(m.materiales[2].kd, glm::vec3(0.547091f, 0.565624f, 0.595981f), 1e-6f),
                  "acmat_2 es el vidrio: gris azulado, opacidad 0,5");
        verificar(cerca(m.materiales[4].kd, glm::vec3(0.0f), 0.0f), "acmat_4 es negro (la tobera)");
        verificar(cerca(m.materiales[1].ns, 64.0f, 0.0f) && cerca(m.materiales[1].ks, glm::vec3(0.5f), 0.0f),
                  "acmat_1: blanco con Ks 0,5 y brillo 64");
    }

    // Los contadores.
    verificar(m.triangulos_archivo == 5310 && m.lineas_ignoradas == 4 && m.normales_calculadas == 0,
              "5310 triángulos en el archivo, 4 líneas ignoradas, todas las normales vienen del archivo");
    verificar(m.triangulos == 10242, "10 242 triángulos = (5310 - 378 del vidrio) x 2 + 378");

    // Las piezas: una por material, con sus triángulos (contando las copias).
    const std::size_t esperados[5] = {2979U * 2U, 1813U * 2U, 378U, 68U * 2U, 72U * 2U};
    bool piezas_ok = m.piezas.size() == 5U;
    for (std::size_t i = 0; piezas_ok && i < 5U; ++i) {
        piezas_ok = m.piezas[i].material == static_cast<int>(i) && triangulos(m.piezas[i].malla) == esperados[i];
        if (!piezas_ok) {
            std::cout << "           (pieza " << i << ": material " << m.piezas[i].material << ", "
                      << triangulos(m.piezas[i].malla) << " triángulos)" << std::endl;
        }
    }
    verificar(piezas_ok, "5 piezas: 2979 x 2, 1813 x 2, 378 (el vidrio, sin copia), 68 x 2 y 72 x 2 triángulos");

    // La caja del modelo (las mismas coordenadas que el .ac).
    glm::vec3 minimo(1e9f), maximo(-1e9f);
    float peor = 0.0f;
    std::size_t vertices = 0;
    for (const PiezaOBJ& p : m.piezas) {
        for (const Vertex& v : p.malla.vertices) {
            minimo = glm::min(minimo, v.position);
            maximo = glm::max(maximo, v.position);
            peor   = std::fmax(peor, std::fabs(glm::length(v.normal) - 1.0f));
        }
        vertices += p.malla.vertices.size();
    }
    verificar(cerca(minimo, glm::vec3(-1.940230f, -0.506002f, -1.741060f), 1e-5f) &&
              cerca(maximo, glm::vec3(1.947950f, 0.803628f, 1.741060f), 1e-5f),
              "la caja: x [-1,940; 1,948] (nariz en -X), y [-0,506; 0,804] (arriba +Y), z ±1,741 (alas)");
    verificar(peor < 1e-5f, "todas las normales son unitarias");
    std::cout << "           " << vertices << " vértices en total (" << sizeof(Vertex) << " bytes cada uno)" << std::endl;

    // Las copias al revés: en una pieza duplicada, cada triángulo tiene su copia
    // con la normal geométrica opuesta, así que la SUMA de todas da cero. En el
    // vidrio (sin copia, una superficie abierta) no.
    bool cancelan = true;
    glm::vec3 suma_vidrio(0.0f);
    for (const PiezaOBJ& p : m.piezas) {
        glm::vec3 suma(0.0f);
        for (std::size_t t = 0; t < triangulos(p.malla); ++t) {
            suma += normal_geometrica(p.malla, t);
        }
        if (p.material == 2) {
            suma_vidrio = suma;
        } else {
            cancelan = cancelan && glm::length(suma) < 1e-4f;
        }
    }
    verificar(cancelan, "en las 4 piezas opacas la suma de las normales geométricas da 0: cada cara tiene su copia al revés");
    verificar(glm::length(suma_vidrio) > 0.1f, "en el vidrio no da 0: no tiene copia");

    // El caché.
    const ModeloOBJ& otra_vez = rm.load_model_obj("s211", "models/s211/s211-v3.obj");
    verificar(&otra_vez == &m && &rm.get_model_obj("s211") == &m,
              "pedirlo de nuevo (load o get) devuelve el MISMO modelo, sin leer el disco");
}

int main()
{
    std::cout << "Prueba del lector OBJ (proyecto final, T4)" << std::endl;
    try {
        prueba_chica();
        prueba_sin_normales();
        prueba_errores();
        prueba_s211();
    } catch (const std::exception& e) {
        std::cout << "  [FALLA] excepción inesperada: " << e.what() << std::endl;
        ++fallas;
    }
    std::cout << "\n" << (fallas == 0 ? "TODO OK" : std::to_string(fallas) + " FALLA(S)") << std::endl;
    return fallas == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
