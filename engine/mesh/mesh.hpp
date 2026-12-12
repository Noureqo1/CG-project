#pragma once

#include <stdint.h>
#include <stddef.h>
#include <vector>

#include <glad/gl.h>
#include <glm.hpp>

struct Color {
    uint8_t r, g, b, a;
};

// The vertex format used by every mesh in the engine.
// The new fields (tex_coord, normal) come after color so that the Phase 1 shapes, which write {position, color}, still compile.
// The normal is not used yet; it is there for lighting in Phase 3.
struct Vertex {
    glm::vec3 position;
    Color color = {255, 255, 255, 255};
    glm::vec2 tex_coord = glm::vec2(0.0f, 0.0f);
    glm::vec3 normal = glm::vec3(0.0f, 0.0f, 0.0f);
};

// The attribute locations every vertex shader must use (layout(location = N) in the shaders).
#define ATTRIB_LOC_POSITION  0
#define ATTRIB_LOC_COLOR     1
#define ATTRIB_LOC_TEXCOORD  2
#define ATTRIB_LOC_NORMAL    3

// The OpenGL code for mesh creation (buffers and vertex array) and drawing.
// Like the rest of the lab code, it has no destructor: call destroy() to free the OpenGL objects.
struct Mesh {
    GLuint vbo = 0, ebo = 0, vao = 0; // vertex buffer object, element buffer object & vertex array object
    GLsizei count = 0; // The number of indices to draw

    // Create a mesh with the following vertices and indices (32-bit indices, so meshes can have more than 65535 vertices).
    void create(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices);
    // Same, for the Phase 1 shapes which build 16-bit indices.
    void create(const std::vector<Vertex>& vertices, const std::vector<uint16_t>& indices);

    // Draw this mesh (the material must be set up before calling this)
    void draw() const;

    // Clean up of opengl objects
    void destroy();
};
