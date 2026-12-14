#pragma once

#include <glm.hpp>

class ColliderComponent;

// World-space collision shapes and overlap tests, used by the CollisionSystem and by game systems.

struct WorldSphere {
    glm::vec3 center;
    float radius;
};

// An axis-aligned box (AABB): its faces are parallel to the world axes.
struct WorldBox {
    glm::vec3 min, max;
};

// The collider's sphere in world space. The center goes through the entity's local-to-world matrix (w = 1),
// and the radius is multiplied by the largest scale of that matrix, so a non-uniform scale gives a sphere that still contains the shape.
WorldSphere get_world_sphere(const ColliderComponent* collider);

// The collider's box in world space: the smallest AABB that contains the (possibly rotated) box.
// For a box with no rotation, or rotated by multiples of 90 degrees, it is exact.
WorldBox get_world_box(const ColliderComponent* collider);

// True if the two spheres overlap: the distance between the centers is less than the sum of the radii.
bool sphere_vs_sphere(const WorldSphere& a, const WorldSphere& b);

// True if the sphere overlaps the box. If so, `push_out` is the smallest move of the sphere that separates them.
bool sphere_vs_box(const WorldSphere& sphere, const WorldBox& box, glm::vec3* push_out = nullptr);
