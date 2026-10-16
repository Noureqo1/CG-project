#pragma once

#include <stdint.h>
#include <stddef.h>
#include <vector>

#include <glad/gl.h>
#include <glm.hpp>

struct Color {
    uint8_t r, g, b, a;
};

// This will be our vertex struct which contains a position and a color.
struct Vertex {
    glm::vec3 position;
    Color color;
};

// The OpenGL code for mesh creation (buffers and vertex array) and drawing.
struct Mesh {
    GLuint vbo = 0, ebo = 0, vao = 0; // vertex buffer object, element buffer object & vertex array object
    GLsizei count = 0; // The number of vertices to draw (will be the number of elements in the element buffer)

    // Create a mesh with the following vertices and indices
    void create(const std::vector<Vertex>& vertices, const std::vector<uint16_t>& indices) {
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), (void*)offsetof(Vertex, color));

        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint16_t), indices.data(), GL_STATIC_DRAW);

        glBindVertexArray(0);
        count = (GLsizei)indices.size();
    }

    // Clean up of opengl objects
    void destroy() {
        if(vao) glDeleteVertexArrays(1, &vao);
        if(vbo) glDeleteBuffers(1, &vbo);
        if(ebo) glDeleteBuffers(1, &ebo);
        vao = vbo = ebo = 0;
        count = 0;
    }

    // Draw this mesh
    void draw() {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_SHORT, 0);
        glBindVertexArray(0);
    }
};
