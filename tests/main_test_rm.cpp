// -----------------------------------------------------------------------------
// test del ResourceManager — C++ puro, sin OpenGL.
// Compilar (desde la raiz del proyecto). Desde el Práctico 08 el módulo usa
// stb_image, por eso hace falta también -I./third_party/stb; desde el proyecto
// final carga modelos con LectorOBJ (TinyOBJLoader), por eso van también
// LectorOBJ.cpp y -I./third_party/tinyobjloader (es UNA sola línea):
//   g++ -std=c++17 -Wall -Wextra -I./src -I./third_party/stb -I./third_party/tinyobjloader src/infraestructura/ResourceManager.cpp src/infraestructura/LectorOBJ.cpp tests/main_test_rm.cpp -o build/test_rm && ./build/test_rm
// -----------------------------------------------------------------------------

#include <cstdlib>                 // EXIT_SUCCESS y EXIT_FAILURE: el resultado del programa de prueba
#include <iostream>                // std::cout y std::cerr: informar cada prueba
#include <stdexcept>               // std::runtime_error: se verifica que los errores se lancen
#include <string>                  // std::string: claves, rutas y contenidos que se comparan

#include "infraestructura/ResourceManager.h"  // la clase que se prueba

namespace {

void check(bool cond, const std::string& description)
{
    std::cout << (cond ? "  [OK]   " : "  [FALLO] ") << description
              << std::endl;
    if (!cond) {
        throw std::runtime_error("prueba fallida: " + description);
    }
}

} // namespace

int main()
{
    try {
        // --------------------------------------------------------------
        // 1. Carga normal: lee los dos archivos desde ./assets/shaders
        // --------------------------------------------------------------
        // Práctico 09: cada etapa es una LISTA de archivos (acá, de uno solo).
        ResourceManager rm("./assets");
        const ShaderSource& tri = rm.load_shader_source(
            "triangle", {"shaders/triangle.vs"}, {"shaders/triangle.fs"});

        std::cout << "1. Carga inicial de 'triangle'" << std::endl;
        check(tri.vs.sources.size() == 1U && !tri.vs.sources[0].empty(),
              "el vertex shader se leyo de disco");
        check(tri.fs.sources.size() == 1U && !tri.fs.sources[0].empty(),
              "el fragment shader se leyo de disco");
        check(tri.vs.sources[0].find("void main") != std::string::npos,
              "el fuente vs tiene contenido esperado");
        // Desde el P09 ningún archivo trae #version: la agrega Shader.
        check(tri.vs.sources[0].compare(0, 8, "#version") != 0,
              "el archivo no empieza con #version (la agrega Shader)");
        check(tri.vs.files[0] == "shaders/triangle.vs",
              "guarda el nombre del archivo (para los mensajes de error)");

        // --------------------------------------------------------------
        // 2. Cacheo: pedir la MISMA clave con LOS MISMOS archivos no vuelve
        //    a leer del disco. Si devuelve exactamente la misma direccion,
        //    es la misma copia en memoria: no hubo segunda lectura.
        // --------------------------------------------------------------
        const ShaderSource& otra_vez = rm.load_shader_source(
            "triangle", {"shaders/triangle.vs"}, {"shaders/triangle.fs"});

        std::cout << "2. Segundo pedido de la misma clave" << std::endl;
        check(&tri == &otra_vez,
              "misma direccion => devolvio el cache (no releyo)");

        // get_ tambien sirve sin tocar disco.
        const ShaderSource& por_get = rm.get_shader_source("triangle");
        check(&tri == &por_get, "get_shader_source devuelve el cache");

        // --------------------------------------------------------------
        // 3. Clave repetida con OTROS archivos: warning y gana el cache.
        // --------------------------------------------------------------
        std::cout << "3. Misma clave con archivos distintos" << std::endl;
        std::cout.flush(); // para que el aviso del modulo (stderr) salga en orden
        const ShaderSource& conflicto = rm.load_shader_source(
            "triangle", {"shaders/inexistentes.vs"}, {"shaders/inexistentes.fs"});
        check(&tri == &conflicto,
              "se conservo la copia cacheada original");

        // --------------------------------------------------------------
        // 3b. Práctico 09: VARIOS archivos en una etapa (el código común
        //     delante del propio). Cada archivo queda como un texto aparte,
        //     en el orden de la lista, y cada uno termina en salto de línea.
        // --------------------------------------------------------------
        const ShaderSource& terreno = rm.load_shader_source(
            "terreno", {"shaders/terreno.vs"},
            {"shaders/iluminacion.glsl", "shaders/terreno.fs"});
        std::cout << "3b. Varios archivos por etapa (P09)" << std::endl;
        check(terreno.fs.sources.size() == 2U && terreno.fs.files.size() == 2U,
              "el fragment tiene dos textos (comun + propio)");
        check(terreno.fs.files[0] == "shaders/iluminacion.glsl" &&
              terreno.fs.files[1] == "shaders/terreno.fs",
              "en el orden de la lista");
        check(terreno.fs.sources[0].find("aplicar_niebla") != std::string::npos,
              "el primero es el codigo comun");
        check(terreno.fs.sources[0].back() == '\n' && terreno.fs.sources[1].back() == '\n',
              "cada texto termina en salto de linea");
        // Mismo nombre de clave con OTRO orden: es otro pedido (el orden cambia
        // el texto que se compila) -> aviso y gana el cache.
        std::cout.flush();
        const ShaderSource& otro_orden = rm.load_shader_source(
            "terreno", {"shaders/terreno.vs"},
            {"shaders/terreno.fs", "shaders/iluminacion.glsl"});
        check(&otro_orden == &terreno && otro_orden.fs.files[0] == "shaders/iluminacion.glsl",
              "otro orden con la misma clave: aviso y se conserva la primera carga");

        // --------------------------------------------------------------
        // 4. Fallo: archivo inexistente -> excepcion, nunca silencio.
        // --------------------------------------------------------------
        bool lanzo = false;
        try {
            rm.load_shader_source("fantasma", {"shaders/no_existe.vs"},
                                  {"shaders/triangle.fs"});
        } catch (const std::runtime_error& e) {
            lanzo = true;
            std::cout << "4. Archivo inexistente" << std::endl;
            std::cout << "  [OK]   excepcion esperada: " << e.what()
                      << std::endl;
        }
        check(lanzo, "load con archivo inexistente lanza runtime_error");

        // 4b. Práctico 09: lista vacía de fragment shader -> excepción.
        lanzo = false;
        try {
            rm.load_shader_source("sin_fragment", {"shaders/triangle.vs"}, {});
        } catch (const std::runtime_error& e) {
            lanzo = true;
            std::cout << "4b. Lista de archivos vacia" << std::endl;
            std::cout << "  [OK]   excepcion esperada: " << e.what() << std::endl;
        }
        check(lanzo, "load sin archivos de fragment lanza runtime_error");

        // --------------------------------------------------------------
        // 5. Fallo: clave que nunca se cargo -> excepcion en get_.
        // --------------------------------------------------------------
        lanzo = false;
        try {
            rm.get_shader_source("nadie_cargo_esto");
        } catch (const std::runtime_error& e) {
            lanzo = true;
            std::cout << "5. Clave inexistente" << std::endl;
            std::cout << "  [OK]   excepcion esperada: " << e.what()
                      << std::endl;
        }
        check(lanzo, "get de clave sin cargar lanza runtime_error");

        // --------------------------------------------------------------
        // 6. clear(): vacia el cache; las referencias viejas quedan
        //    invalidas y las claves ya no resuelven.
        // --------------------------------------------------------------
        rm.clear();
        lanzo = false;
        try {
            rm.get_shader_source("triangle");
        } catch (const std::runtime_error&) {
            lanzo = true;
        }

        std::cout << "6. clear()" << std::endl;
        check(lanzo, "tras clear(), la clave ya no esta disponible");

        // ==============================================================
        // Práctico 08 — IMÁGENES (stb_image). Siguen siendo C++ puro:
        // decodificar una imagen no necesita OpenGL.
        // ==============================================================

        // 7. Carga normal: grass.png es RGB (3 canales) de 256x256; se
        //    guarda SIEMPRE como RGBA (4 bytes por texel).
        const ImageData& pasto = rm.load_image("pasto", "textures/suelo/grass.png", true);
        std::cout << "7. Carga de una imagen" << std::endl;
        check(pasto.width == 256 && pasto.height == 256, "tamano 256x256");
        check(pasto.channels == 3, "el archivo tiene 3 canales (informativo)");
        check(pasto.pixels.size() == 256U * 256U * 4U, "pixels en RGBA: 4 bytes por texel");

        // 8. Caché: el mismo pedido devuelve la MISMA imagen (sin leer el disco).
        const ImageData& pasto2 = rm.load_image("pasto", "textures/suelo/grass.png", true);
        std::cout << "8. Cache de imagenes" << std::endl;
        check(&pasto == &pasto2, "el segundo pedido devuelve la copia en cache");

        // 9. Volteo vertical: la misma imagen con y sin flip (DOS claves). La
        //    fila 0 de una tiene que ser la ULTIMA fila de la otra. Esto
        //    tambien prueba que stbi_set_flip_vertically_on_load se fija en
        //    CADA carga (es un estado global de stb).
        const ImageData& sin_flip = rm.load_image("pasto_sin_flip", "textures/suelo/grass.png", false);
        const std::size_t fila = 256U * 4U;   // bytes por fila
        bool invertida = true;
        for (std::size_t b = 0; b < fila; ++b) {
            if (pasto.pixels[b] != sin_flip.pixels[255U * fila + b]) {
                invertida = false;
                break;
            }
        }
        std::cout << "9. Volteo vertical" << std::endl;
        check(invertida, "fila 0 con flip == ultima fila sin flip");

        // 10. Misma clave con OTRO flip: aviso + gana el cache (como shaders).
        std::cout << "10. Misma clave con otro flip" << std::endl;
        std::cout.flush();
        const ImageData& conflicto_img = rm.load_image("pasto", "textures/suelo/grass.png", false);
        check(&conflicto_img == &pasto, "se conserva la primera carga");

        // 11. unload_image: libera la copia de la CPU; get_image ya no la encuentra.
        std::cout << "11. unload_image" << std::endl;
        check(rm.unload_image("pasto"), "unload_image devuelve true si la clave estaba");
        check(!rm.unload_image("pasto"), "y false si ya no estaba");
        lanzo = false;
        try {
            rm.get_image("pasto");
        } catch (const std::runtime_error&) {
            lanzo = true;
        }
        check(lanzo, "get_image de una imagen liberada lanza runtime_error");

        // 12. Archivo inexistente -> excepción con mensaje claro.
        lanzo = false;
        try {
            rm.load_image("fantasma", "textures/no_existe.png", true);
        } catch (const std::runtime_error& e) {
            lanzo = true;
            std::cout << "12. Imagen inexistente" << std::endl;
            std::cout << "  [OK]   excepcion esperada: " << e.what() << std::endl;
        }
        check(lanzo, "load_image con archivo inexistente lanza runtime_error");
    } catch (const std::exception& e) {
        std::cerr << "\nERROR: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    std::cout << "\nTodas las pruebas pasaron." << std::endl;
    return EXIT_SUCCESS;
}
