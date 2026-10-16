#include "shapes.hpp"

#include <gtc/constants.hpp>

// A 5-point star drawn as a triangle fan around its center.
// The rim has 10 vertices alternating between the outer tips and the inner corners.
Mesh create_star_mesh() {
    const int points = 5;
    const float outer_radius = 1.0f;
    const float inner_radius = 0.4f;

    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;

    // Center vertex (pale yellow)
    vertices.push_back({ glm::vec3(0.0f, 0.0f, 0.0f), {255, 250, 200, 255} });

    const int rim_count = points * 2;
    for(int i = 0; i < rim_count; i++) {
        // Start at the top (90 degrees) and step by 36 degrees
        float angle = glm::half_pi<float>() + i * glm::two_pi<float>() / rim_count;
        bool is_tip = (i % 2 == 0);
        float radius = is_tip ? outer_radius : inner_radius;
        Color color = is_tip ? Color{255, 140, 0, 255} : Color{255, 210, 40, 255};
        vertices.push_back({ glm::vec3(radius * glm::cos(angle), radius * glm::sin(angle), 0.0f), color });
    }

    // Fan: (center, i, i+1), wrapping the last rim vertex back to the first
    for(int i = 0; i < rim_count; i++) {
        indices.push_back(0);
        indices.push_back((uint16_t)(1 + i));
        indices.push_back((uint16_t)(1 + (i + 1) % rim_count));
    }

    Mesh mesh;
    mesh.create(vertices, indices);
    return mesh;
}
