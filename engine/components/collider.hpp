#pragma once

#include <stdio.h>
#include <string>

#include <glm.hpp>

#include "../ecs/component.hpp"

// Gives an entity a simple collision shape, written in the entity's local space and moved, rotated and scaled
// with it (see engine/physics/collision.hpp for the world-space versions and the overlap tests).
//   - "sphere": a center and a radius.
//   - "box":    a center and half sizes. In world space it becomes the axis-aligned box (AABB) around the rotated box.
// Two flags tell the CollisionSystem how to treat the collider:
//   - solid:   other colliders cannot enter it (walls, houses, trees).
//   - dynamic: the entity moves, and the CollisionSystem pushes it out of every solid collider it overlaps (the player).
// A collider with neither flag is only a trigger: systems can test it for overlaps (e.g. items to collect).
class ColliderComponent : public Component {
public:
    enum class Shape { Sphere, Box };

    Shape shape = Shape::Sphere;
    glm::vec3 center = glm::vec3(0.0f);       // In the entity's local space
    float radius = 0.5f;                      // (sphere) in the entity's local space
    glm::vec3 half_size = glm::vec3(0.5f);    // (box) default: the unit cube mesh, from -0.5 to 0.5
    bool solid = false;
    bool dynamic = false;

    // Reads {"shape": "sphere" or "box", "center": [x, y, z], "radius": r, "halfSize": [x, y, z] or a number,
    //        "solid": false, "dynamic": false}
    void deserialize(const json& data) override {
        if(!data.is_object()) return;
        std::string shape_name = data.value("shape", std::string("sphere"));
        if(shape_name == "box") shape = Shape::Box;
        else if(shape_name == "sphere") shape = Shape::Sphere;
        else printf("Unknown collider shape \"%s\" (use \"sphere\" or \"box\")\n", shape_name.c_str());
        center = data.value("center", center);
        radius = data.value("radius", radius);
        half_size = data.value("halfSize", half_size);
        solid = data.value("solid", solid);
        dynamic = data.value("dynamic", dynamic);
    }
};
