#include "mesh.hpp"

void Mesh::create(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices) {
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    // Each attribute reads its part of the Vertex struct. The stride is the size of a whole vertex.
    glEnableVertexAttribArray(ATTRIB_LOC_POSITION);
    glVertexAttribPointer(ATTRIB_LOC_POSITION, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

    // The color is stored as 4 bytes (0-255) and normalized to 0-1 when read by the shader.
    glEnableVertexAttribArray(ATTRIB_LOC_COLOR);
    glVertexAttribPointer(ATTRIB_LOC_COLOR, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), (void*)offsetof(Vertex, color));

    glEnableVertexAttribArray(ATTRIB_LOC_TEXCOORD);
    glVertexAttribPointer(ATTRIB_LOC_TEXCOORD, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, tex_coord));

    glEnableVertexAttribArray(ATTRIB_LOC_NORMAL);
    glVertexAttribPointer(ATTRIB_LOC_NORMAL, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);
    count = (GLsizei)indices.size();
}

void Mesh::create(const std::vector<Vertex>& vertices, const std::vector<uint16_t>& indices) {
    create(vertices, std::vector<GLuint>(indices.begin(), indices.end()));
}

void Mesh::draw() const {
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Mesh::destroy() {
    if(vao) glDeleteVertexArrays(1, &vao);
    if(vbo) glDeleteBuffers(1, &vbo);
    if(ebo) glDeleteBuffers(1, &ebo);
    vao = vbo = ebo = 0;
    count = 0;
}
