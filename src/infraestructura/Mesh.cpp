// -----------------------------------------------------------------------------
// Mesh.cpp — implementacion
// Carga con DSA (Direct State Access, GL 4.5): se nombran los objetos por su
// ID sin bindearlos (no se usa glBindVertexArray/glBindBuffer aca).
// -----------------------------------------------------------------------------

#include "infraestructura/Mesh.h"  // la declaración de la clase que se implementa acá

#include <cstddef>              // offsetof
#include <glad/gl.h>    // funciones de OpenGL (glCreateBuffers, glCreateVertexArrays, ...)

Mesh::~Mesh()
{
    clear();
}

Mesh::Mesh(Mesh&& other) noexcept
    : vao_(other.vao_)
    , vbo_(other.vbo_)
    , ebo_(other.ebo_)
    , count_(other.count_)
{
    other.vao_ = other.vbo_ = other.ebo_ = 0U;   // el movido queda vacío
    other.count_ = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept
{
    if (this != &other) {
        clear();                                 // liberar lo que yo poseía
        vao_ = other.vao_;
        vbo_ = other.vbo_;
        ebo_ = other.ebo_;
        count_ = other.count_;
        other.vao_ = other.vbo_ = other.ebo_ = 0U;
        other.count_ = 0;
    }
    return *this;
}

void Mesh::load(const MeshData& data)
{
    // Si el objeto ya tenia una malla cargada, se libera primero: load() se
    // puede llamar varias veces sin perder memoria en la GPU.
    clear();

    if (data.vertices.empty()) {
        return;                                  // nada que subir
    }

    // VAO: recuerda la organizacion de los buffers y sus atributos.
    // ACÁ es donde vao_ recibe su valor: OpenGL crea el objeto VAO y guarda
    // su NOMBRE (un entero que apunta a memoria de la GPU) en vao_. En el
    // header solo estaba DECLARADO (inicializado en 0); es load() quien le da
    // el valor real. Después vao() solo devuelve ese entero para bindearlo.
    glCreateVertexArrays(1, &vao_);

    // VBO: UN solo buffer con la tupla completa entrelazada (posicion +
    // normal + coordenadas de textura por vertice, en memoria de Vertex).
    // El stride es sizeof(Vertex).
    glCreateBuffers(1, &vbo_);
    glNamedBufferData(vbo_,
                      static_cast<GLsizeiptr>(data.vertices.size() * sizeof(Vertex)),
                      data.vertices.data(), GL_STATIC_DRAW);
    glVertexArrayVertexBuffer(vao_, 0, vbo_, 0,
                              static_cast<GLsizei>(sizeof(Vertex)));

    // Los atributos van sobre el MISMO buffer entrelazado (tres en el
    // Práctico 03; cinco desde el 09). Las ubicaciones
    // (0, 1, 2, ...) deben coincidir con los layout(location = ...) del vertex
    // shader. Los desplazamientos se calculan con offsetof: al cambiar la
    // tupla en el Práctico 03 solo se toco ESTE archivo (y el shader), tal
    // como se habia previsto en el Práctico 02.

    // Atributo 0 -> location = 0 (aPos): 3 floats de posicion.
    glVertexArrayAttribFormat(vao_, 0, 3, GL_FLOAT, GL_FALSE,
                              static_cast<GLuint>(offsetof(Vertex, position)));
    glVertexArrayAttribBinding(vao_, 0, 0);
    glEnableVertexArrayAttrib(vao_, 0);

    // Atributo 1 -> location = 1 (aNormal): 3 floats de normal.
    glVertexArrayAttribFormat(vao_, 1, 3, GL_FLOAT, GL_FALSE,
                              static_cast<GLuint>(offsetof(Vertex, normal)));
    glVertexArrayAttribBinding(vao_, 1, 0);
    glEnableVertexArrayAttrib(vao_, 1);

    // Atributo 2 -> location = 2 (aTexCoords): 2 floats de (u, v).
    glVertexArrayAttribFormat(vao_, 2, 2, GL_FLOAT, GL_FALSE,
                              static_cast<GLuint>(offsetof(Vertex, tex_coords)));
    glVertexArrayAttribBinding(vao_, 2, 0);
    glEnableVertexArrayAttrib(vao_, 2);

    // Atributo 3 -> location = 3 (aZc): 1 float, la altura del nivel grueso
    // (geometry clipmaps, Práctico 07, LOD). Como se anticipó en el Práctico 02:
    // un campo más en Vertex = un par Format/Enable más acá + un location más
    // en el shader.
    glVertexArrayAttribFormat(vao_, 3, 1, GL_FLOAT, GL_FALSE,
                              static_cast<GLuint>(offsetof(Vertex, altura_gruesa)));
    glVertexArrayAttribBinding(vao_, 3, 0);
    glEnableVertexArrayAttrib(vao_, 3);

    // Atributo 4 -> location = 4 (aNormalGruesa): 3 floats, la normal del nivel
    // grueso (Práctico 09, Parte 2: geomorphing de la normal). Mismo
    // procedimiento que el atributo 3: un campo más en Vertex, un par
    // Format/Enable más acá y un location más en terreno.vs. Los shaders que no
    // lo declaran (el del avión) simplemente no lo leen.
    glVertexArrayAttribFormat(vao_, 4, 3, GL_FLOAT, GL_FALSE,
                              static_cast<GLuint>(offsetof(Vertex, normal_gruesa)));
    glVertexArrayAttribBinding(vao_, 4, 0);
    glEnableVertexArrayAttrib(vao_, 4);

    // EBO (opcional): lista de indices de los triangulos, a la ranura
    // dedicada del VAO.
    if (!data.indices.empty()) {
        glCreateBuffers(1, &ebo_);
        glNamedBufferData(ebo_,
                          static_cast<GLsizeiptr>(data.indices.size() * sizeof(unsigned int)),
                          data.indices.data(), GL_STATIC_DRAW);
        glVertexArrayElementBuffer(vao_, ebo_);
        count_ = static_cast<int>(data.indices.size());
    } else {
        count_ = static_cast<int>(data.vertices.size());
    }
}

void Mesh::actualizar_vertices(const std::vector<Vertex>& vertices)
{
    // Reescribe el VBO existente (mismo tamaño). Si todavía no hay buffer, se
    // delega en load() para no dejar la malla a medio armar.
    if (vbo_ == 0U || vertices.empty()) {
        return;
    }
    // Reescribe el buffer existente (mas barato)
    // A diferencia de glNamedBufferData() que lo recrea
    glNamedBufferSubData(vbo_, 0,
                         static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                         vertices.data());
}

void Mesh::actualizar_indices(const std::vector<unsigned int>& indices)
{
    // Igual que actualizar_vertices pero para el EBO. Solo si la cantidad no
    // cambia (si cambiara habría que recrear el buffer con load()).
    if (ebo_ == 0U || static_cast<int>(indices.size()) != count_) {
        return;
    }
    glNamedBufferSubData(ebo_, 0,
                         static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                         indices.data());
}

void Mesh::clear(void)
{
    // glDelete*(0) no hace nada: borrar dos veces no rompe y no se necesita
    // una bandera auxiliar que diga "tengo o no tengo recursos".
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
    glDeleteBuffers(1, &ebo_);
    vao_ = vbo_ = ebo_ = 0U;
    count_ = 0;
}