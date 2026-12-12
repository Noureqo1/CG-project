#pragma once

#include <glm.hpp>

#include "../ecs/component.hpp"

// Gives an entity a constant motion: the MovementSystem adds the velocities to its local transform every frame.
// Because the motion is applied to the local transform, children move with their parents (e.g. a moon orbiting a planet).
class MovementComponent : public Component {
public:
    glm::vec3 linear_velocity = glm::vec3(0.0f);  // Units per second, in the parent's space
    glm::vec3 angular_velocity = glm::vec3(0.0f); // Radians per second (pitch, yaw, roll)

    // Reads {"linearVelocity": [x, y, z], "angularVelocity": [pitch, yaw, roll] (degrees per second)}
    void deserialize(const json& data) override {
        if(!data.is_object()) return;
        linear_velocity = data.value("linearVelocity", linear_velocity);
        angular_velocity = read_degrees(data, "angularVelocity", glm::degrees(angular_velocity));
    }
};
