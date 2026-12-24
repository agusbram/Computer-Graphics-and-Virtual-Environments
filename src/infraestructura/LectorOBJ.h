// -----------------------------------------------------------------------------
// LectorOBJ.h — lee un modelo Wavefront OBJ + MTL (proyecto final, T4: el S-211)
//
// Decisión 26: el avión se lee del .obj con la biblioteca TINYOBJLOADER (la que
// nombró el profesor en la clase del 27/11; v2.0.1, licencia MIT, un solo
// archivo en third_party/tinyobjloader/). La biblioteca hace la parte difícil:
//   - lee el texto del .obj y del .mtl;
//   - corta en triángulos los polígonos de más de tres lados, con su propio
//     RECORTE DE OREJAS (el S-211 tiene 22 polígonos cóncavos: de 5310
//     triángulos, solo 6 astillas de menos de 1 cm² quedan al revés).
// Lo propio es convertir lo que devuelve en las mallas del proyecto (MeshData),
// una por material, y DUPLICAR las caras para verlas de los dos lados (decisión
// 27). Las normales vienen en el archivo: no se calculan.
//
// QUIÉN HACE QUÉ: ResourceManager::load_model_obj valida el archivo, llama a
// leer_obj y guarda el resultado en su caché. leer_obj_de_texto es para el
// test: lee un modelo chico escrito en memoria, sin archivos.
// -----------------------------------------------------------------------------

#pragma once

#include <string>   // std::string: la ruta del archivo o el texto del modelo

#include "datos/ModeloOBJ.h"  // ModeloOBJ: lo que devuelve (materiales + una pieza por material)

// Lee el .obj de `archivo` (ruta completa) y el .mtl que nombra su línea
// "mtllib", que tiene que estar en la misma carpeta.
// Lanza std::runtime_error si no se puede leer, si un índice está fuera de
// rango o si el modelo no tiene ninguna cara.
ModeloOBJ leer_obj(const std::string& archivo);

// Lo mismo, desde dos textos en memoria (para el test). Ojo: TinyOBJLoader lee
// `mtl` solo si `obj` tiene una línea "mtllib" (con cualquier nombre).
ModeloOBJ leer_obj_de_texto(const std::string& obj, const std::string& mtl);
