#include "shapes.hpp"

#include <gtc/constants.hpp>

// Appends a filled disc (triangle fan) to the vertex and index lists.
static void append_disc(std::vector<Vertex>& vertices, std::vector<uint16_t>& indices,
                        glm::vec2 center, float radius, Color color, int segments) {
    uint16_t base = (uint16_t)vertices.size();
    vertices.push_back({ glm::vec3(center, 0.0f), color });
    for(int i = 0; i < segments; i++) {
        float angle = i * glm::two_pi<float>() / segments;
        glm::vec2 p = center + radius * glm::vec2(glm::cos(angle), glm::sin(angle));
        vertices.push_back({ glm::vec3(p, 0.0f), color });
    }
    for(int i = 0; i < segments; i++) {
        indices.push_back(base);
        indices.push_back((uint16_t)(base + 1 + i));
        indices.push_back((uint16_t)(base + 1 + (i + 1) % segments));
    }
}

// Appends a thick arc (a band between two radii) between two angles.
static void append_arc(std::vector<Vertex>& vertices, std::vector<uint16_t>& indices,
                       glm::vec2 center, float inner_radius, float outer_radius,
                       float start_angle, float end_angle, Color color, int segments) {
    uint16_t base = (uint16_t)vertices.size();
    for(int i = 0; i <= segments; i++) {
        float angle = start_angle + (end_angle - start_angle) * i / segments;
        glm::vec2 dir = glm::vec2(glm::cos(angle), glm::sin(angle));
        vertices.push_back({ glm::vec3(center + inner_radius * dir, 0.0f), color });
        vertices.push_back({ glm::vec3(center + outer_radius * dir, 0.0f), color });
    }
    // Each step between two consecutive (inner, outer) pairs forms a quad = 2 triangles
    for(int i = 0; i < segments; i++) {
        uint16_t in0 = (uint16_t)(base + 2 * i), out0 = in0 + 1;
        uint16_t in1 = in0 + 2, out1 = in0 + 3;
        indices.insert(indices.end(), { in0, out0, out1, out1, in1, in0 });
    }
}

// A smiley face: a yellow disc with two eyes and a smiling mouth.
// All the parts live in one mesh. Since depth testing is off, triangles that come
// later in the index buffer are drawn on top of earlier ones.
Mesh create_smiley_mesh() {
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;

    const Color yellow = {255, 215, 0, 255};
    const Color black = {30, 30, 30, 255};

    // Face
    append_disc(vertices, indices, glm::vec2(0.0f, 0.0f), 1.0f, yellow, 64);
    // Eyes
    append_disc(vertices, indices, glm::vec2(-0.35f, 0.3f), 0.12f, black, 24);
    append_disc(vertices, indices, glm::vec2( 0.35f, 0.3f), 0.12f, black, 24);
    // Mouth: the lower part of a circle, from 200 to 340 degrees
    append_arc(vertices, indices, glm::vec2(0.0f, 0.0f), 0.5f, 0.62f,
               glm::radians(200.0f), glm::radians(340.0f), black, 24);

    Mesh mesh;
    mesh.create(vertices, indices);
    return mesh;
}
