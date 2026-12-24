# Modelos 3D: origen y licencias

Fuente y licencia de cada modelo que usa el proyecto. Antes de agregar un modelo nuevo, anotalo acá (igual que las texturas en [`../textures/LICENCIAS.md`](../textures/LICENCIAS.md)).

| Archivo | Qué es | Origen | Licencia |
|---|---|---|---|
| `s211/s211-v3.obj` + `s211/s211-v3.mtl` | El entrenador **SIAI-Aermacchi S-211** en formato **Wavefront OBJ** (texto) con sus materiales. Una sola pieza: 2877 vértices, 11 060 normales y coordenadas de textura (una por esquina), 2855 caras de 3 a 7 lados y 5 materiales. No trae imagen de textura. | Aula virtual del curso, proyecto final, pestaña "Aeronave": `Final/siai-aermacchi-s211.zip` (descargado el 29-nov-2026). Se copiaron **sin cambios**. | Material de la cátedra. Según la cátedra, el modelo está basado en la geometría del **Dornier Alpha Jet de FlightGear 1.9.1**, cuyos modelos son "de distribución libre". |

El zip también trae el mismo avión en formato **AC3D** (`s211-v3.ac`, con las piezas separadas por nombre). Se usó hasta el 23-dic con un lector propio y se reemplazó por el `.obj` (proyecto final, decisiones 26 a 28): no está en `assets/`.

La biblioteca que lee el `.obj` es **TinyOBJLoader v2.0.1** (`third_party/tinyobjloader/tiny_obj_loader.h`, de [github.com/tinyobjloader/tinyobjloader](https://github.com/tinyobjloader/tinyobjloader)), con licencia **MIT** (el texto está al principio del archivo).
