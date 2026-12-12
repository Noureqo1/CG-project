#pragma once

#include <glm.hpp>

#include "../ecs/component.hpp"

// Marks a camera entity as controllable with the mouse and keyboard. The FreeCameraControllerSystem reads these settings.
class FreeCameraControllerComponent : public Component {
public:
    float rotation_sensitivity = 0.005f;                    // Radians of rotation per pixel of mouse movement
    glm::vec3 position_sensitivity = glm::vec3(3.0f);       // Movement speed in units per second (x: right, y: up, z: forward)
    float speedup_factor = 5.0f;                            // The speed is multiplied by this while Left-Shift is held

    // Reads {"rotationSensitivity": 0.005, "positionSensitivity": [3, 3, 3] or 3, "speedupFactor": 5}
    void deserialize(const json& data) override {
        if(!data.is_object()) return;
        rotation_sensitivity = data.value("rotationSensitivity", rotation_sensitivity);
        position_sensitivity = data.value("positionSensitivity", position_sensitivity);
        speedup_factor = data.value("speedupFactor", speedup_factor);
    }
};
