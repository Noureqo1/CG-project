#include "mesh-utils.hpp"

#include <stdio.h>
#include <map>
#include <tuple>

#include <gtc/constants.hpp>
#include <tinyobj/tiny_obj_loader.h>

#include "shapes/shapes.hpp"

Mesh* mesh_utils::load_obj(const std::string& path) {
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn, err;

    // tinyobj parses the file and splits every polygon into triangles.
    if(!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path.c_str())) {
        printf("Failed to load OBJ file \"%s\": %s\n", path.c_str(), err.c_str());
        return nullptr;
    }
    if(!warn.empty()) printf("Warning while loading \"%s\": %s\n", path.c_str(), warn.c_str());

    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;
    // In an OBJ file, each corner of a face picks a position, a texture coordinate and a normal separately.
    // OpenGL needs one index per vertex, so each distinct (position, texcoord, normal) combination becomes one vertex.
    // This map remembers the combinations we already created so they are shared instead of duplicated.
    std::map<std::tuple<int, int, int>, GLuint> vertex_map;

    for(const tinyobj::shape_t& shape : shapes) {
        for(const tinyobj::index_t& index : shape.mesh.indices) {
            auto key = std::make_tuple(index.vertex_index, index.texcoord_index, index.normal_index);
            auto found = vertex_map.find(key);
            if(found != vertex_map.end()) {
                indices.push_back(found->second);
                continue;
            }

            Vertex vertex;
            vertex.position = {
                attrib.vertices[3 * index.vertex_index + 0],
                attrib.vertices[3 * index.vertex_index + 1],
                attrib.vertices[3 * index.vertex_index + 2],
            };
            // tinyobj fills the colors with white when the file has no vertex colors.
            if(3 * index.vertex_index + 2 < (int)attrib.colors.size()) {
                vertex.color = {
                    (uint8_t)(attrib.colors[3 * index.vertex_index + 0] * 255),
                    (uint8_t)(attrib.colors[3 * index.vertex_index + 1] * 255),
                    (uint8_t)(attrib.colors[3 * index.vertex_index + 2] * 255),
                    255,
                };
            }
            if(index.texcoord_index >= 0) {
                vertex.tex_coord = {
                    attrib.texcoords[2 * index.texcoord_index + 0],
                    attrib.texcoords[2 * index.texcoord_index + 1],
                };
            }
            if(index.normal_index >= 0) {
                vertex.normal = {
                    attrib.normals[3 * index.normal_index + 0],
                    attrib.normals[3 * index.normal_index + 1],
                    attrib.normals[3 * index.normal_index + 2],
                };
            }

            GLuint new_index = (GLuint)vertices.size();
            vertices.push_back(vertex);
            vertex_map[key] = new_index;
            indices.push_back(new_index);
        }
    }

    Mesh* mesh = new Mesh();
    mesh->create(vertices, indices);
    return mesh;
}

// A 1x1x1 cube centered at the origin. Each face has its own 4 vertices so it can have its own normal and UVs.
static Mesh* create_cube() {
    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;
    // For each face: its normal, and the two directions that point "right" and "up" on that face when seen from outside.
    const glm::vec3 faces[6][3] = {
        {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}}, {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}},
        {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}}, {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}},
        {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}}, {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}},
    };
    const glm::vec2 corners[4] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for(const auto& face : faces) {
        GLuint base = (GLuint)vertices.size();
        for(const glm::vec2& c : corners) {
            Vertex v;
            v.position = 0.5f * (face[0] + c.x * face[1] + c.y * face[2]);
            v.tex_coord = 0.5f * (c + 1.0f);
            v.normal = face[0];
            vertices.push_back(v);
        }
        // Two counter-clockwise triangles (seen from outside), so back-face culling keeps the outside.
        indices.insert(indices.end(), {base, base + 1, base + 2, base + 2, base + 3, base});
    }
    Mesh* mesh = new Mesh();
    mesh->create(vertices, indices);
    return mesh;
}

// A sphere of radius 1 made of rings (latitude) and segments (longitude).
// u follows the longitude and v the latitude, so an equirectangular image wraps around it (used for the sky).
static Mesh* create_sphere(int rings = 32, int segments = 64) {
    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;
    for(int r = 0; r <= rings; r++) {
        float v = (float)r / rings;
        float latitude = (v - 0.5f) * glm::pi<float>();
        for(int s = 0; s <= segments; s++) {
            float u = (float)s / segments;
            float longitude = u * glm::two_pi<float>();
            Vertex vertex;
            vertex.position = glm::vec3(glm::cos(latitude) * glm::cos(longitude), glm::sin(latitude), -glm::cos(latitude) * glm::sin(longitude));
            vertex.normal = vertex.position;
            vertex.tex_coord = glm::vec2(u, v);
            vertices.push_back(vertex);
        }
    }
    for(int r = 0; r < rings; r++) {
        for(int s = 0; s < segments; s++) {
            GLuint a = r * (segments + 1) + s, b = a + 1, c = a + segments + 1, d = c + 1;
            indices.insert(indices.end(), {a, b, d, d, c, a});
        }
    }
    Mesh* mesh = new Mesh();
    mesh->create(vertices, indices);
    return mesh;
}

// A 1x1 plane on the XZ plane facing +Y.
static Mesh* create_plane() {
    std::vector<Vertex> vertices = {
        {{-0.5f, 0.0f,  0.5f}, {255, 255, 255, 255}, {0, 0}, {0, 1, 0}},
        {{ 0.5f, 0.0f,  0.5f}, {255, 255, 255, 255}, {1, 0}, {0, 1, 0}},
        {{ 0.5f, 0.0f, -0.5f}, {255, 255, 255, 255}, {1, 1}, {0, 1, 0}},
        {{-0.5f, 0.0f, -0.5f}, {255, 255, 255, 255}, {0, 1}, {0, 1, 0}},
    };
    std::vector<GLuint> indices = {0, 1, 2, 2, 3, 0};
    Mesh* mesh = new Mesh();
    mesh->create(vertices, indices);
    return mesh;
}

Mesh* mesh_utils::create_builtin(const std::string& name) {
    if(name == "cube") return create_cube();
    if(name == "sphere") return create_sphere();
    if(name == "plane") return create_plane();
    // The Phase 1 shapes return a Mesh by value; we copy its OpenGL handles into a heap-allocated Mesh.
    if(name == "star") return new Mesh(create_star_mesh());
    if(name == "heart") return new Mesh(create_heart_mesh());
    if(name == "smiley") return new Mesh(create_smiley_mesh());
    printf("Unknown builtin mesh \"%s\"\n", name.c_str());
    return nullptr;
}

Mesh* mesh_utils::load(const std::string& value) {
    const std::string prefix = "builtin:";
    if(value.rfind(prefix, 0) == 0) return create_builtin(value.substr(prefix.size()));
    return load_obj(value);
}
