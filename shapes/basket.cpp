#include "shapes.hpp"

// The basket is a plain rectangle centered at the origin, going from (-1, -1) to (1, 1).
// Because its half-size is 1, scaling it by (half_width, half_height) gives its exact size on screen.
Mesh create_basket_mesh() {
    const Color orange = {230, 150, 50, 255};

    std::vector<Vertex> vertices = {
        { glm::vec3(-1.0f, -1.0f, 0.0f), orange }, // 0: bottom-left
        { glm::vec3( 1.0f, -1.0f, 0.0f), orange }, // 1: bottom-right
        { glm::vec3( 1.0f,  1.0f, 0.0f), orange }, // 2: top-right
        { glm::vec3(-1.0f,  1.0f, 0.0f), orange }, // 3: top-left
    };

    // Two triangles that share the diagonal 0-2
    std::vector<uint16_t> indices = {
        0, 1, 2,
        2, 3, 0,
    };

    Mesh mesh;
    mesh.create(vertices, indices);
    return mesh;
}
