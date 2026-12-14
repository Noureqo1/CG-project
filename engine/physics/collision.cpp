#include "collision.hpp"

#include "../components/collider.hpp"
#include "../ecs/entity.hpp"

WorldSphere get_world_sphere(const ColliderComponent* collider) {
    glm::mat4 M = collider->owner->get_local_to_world_matrix();
    glm::vec3 center = glm::vec3(M * glm::vec4(collider->center, 1.0f));
    // The columns of M are the entity's local axes in world space; their lengths are the scales along them.
    float scale = glm::max(glm::length(glm::vec3(M[0])), glm::max(glm::length(glm::vec3(M[1])), glm::length(glm::vec3(M[2]))));
    return { center, collider->radius * scale };
}

WorldBox get_world_box(const ColliderComponent* collider) {
    glm::mat4 M = collider->owner->get_local_to_world_matrix();
    glm::vec3 center = glm::vec3(M * glm::vec4(collider->center, 1.0f));
    // How far the box reaches along world axis i: each local half size h_j adds |M[j][i]| * h_j (M[j] is column j).
    // With no rotation this is just scale * half size; with a rotation it is the AABB around the rotated box.
    glm::vec3 extent(0.0f);
    for(int j = 0; j < 3; j++) extent += glm::abs(glm::vec3(M[j])) * collider->half_size[j];
    return { center - extent, center + extent };
}

bool sphere_vs_sphere(const WorldSphere& a, const WorldSphere& b) {
    glm::vec3 d = a.center - b.center;
    float r = a.radius + b.radius;
    return glm::dot(d, d) < r * r; // Compare squared lengths, so no square root is needed
}

bool sphere_vs_box(const WorldSphere& sphere, const WorldBox& box, glm::vec3* push_out) {
    // The point of the box closest to the sphere's center: clamp the center into the box on each axis.
    glm::vec3 closest = glm::clamp(sphere.center, box.min, box.max);
    glm::vec3 d = sphere.center - closest;
    float distance_squared = glm::dot(d, d);
    if(distance_squared >= sphere.radius * sphere.radius) return false;

    if(push_out) {
        if(distance_squared > 1e-8f) {
            // The center is outside the box: push it away from the closest point until the gap equals the radius.
            float distance = glm::sqrt(distance_squared);
            *push_out = d / distance * (sphere.radius - distance);
        } else {
            // The center is inside the box: leave through the nearest face.
            glm::vec3 to_min = sphere.center - box.min, to_max = box.max - sphere.center;
            float best = to_min.x;
            *push_out = glm::vec3(-(to_min.x + sphere.radius), 0.0f, 0.0f);
            for(int i = 0; i < 3; i++) {
                if(to_min[i] < best) { best = to_min[i]; *push_out = glm::vec3(0.0f); (*push_out)[i] = -(to_min[i] + sphere.radius); }
                if(to_max[i] < best) { best = to_max[i]; *push_out = glm::vec3(0.0f); (*push_out)[i] = to_max[i] + sphere.radius; }
            }
        }
    }
    return true;
}
