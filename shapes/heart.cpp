#include "shapes.hpp"

#include <gtc/constants.hpp>

// A heart drawn as a triangle fan around the origin.
// The rim follows the classic parametric heart curve:
//   x = 16 sin^3(t)
//   y = 13 cos(t) - 5 cos(2t) - 2 cos(3t) - cos(4t)
// scaled down by 17 so it fits inside a radius of about 1.
Mesh create_heart_mesh() {
    const int segments = 64;

    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;

    // Center vertex (pink). The origin lies inside the heart, so every rim point is visible from it.
    vertices.push_back({ glm::vec3(0.0f, 0.0f, 0.0f), {255, 150, 180, 255} });

    for(int i = 0; i < segments; i++) {
        float t = i * glm::two_pi<float>() / segments;
        float s = glm::sin(t);
        float x = 16.0f * s * s * s;
        float y = 13.0f * glm::cos(t) - 5.0f * glm::cos(2.0f * t) - 2.0f * glm::cos(3.0f * t) - glm::cos(4.0f * t);
        vertices.push_back({ glm::vec3(x / 17.0f, y / 17.0f, 0.0f), {220, 20, 60, 255} });
    }

    for(int i = 0; i < segments; i++) {
        indices.push_back(0);
        indices.push_back((uint16_t)(1 + i));
        indices.push_back((uint16_t)(1 + (i + 1) % segments));
    }

    Mesh mesh;
    mesh.create(vertices, indices);
    return mesh;
}
