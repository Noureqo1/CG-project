#pragma once

#include <glm.hpp>

#include "../ecs/component.hpp"

// Makes an entity a character that walks on the ground (the X-Z plane), read by the CharacterControllerSystem:
// W/S walk forward/backward, A/D strafe, the mouse (left button held) or the Left/Right arrows turn, Left-Shift sprints.
// A camera placed as a child of the character follows it through the scene graph.
class CharacterControllerComponent : public Component {
public:
    float move_speed = 5.0f;            // Units per second
    float sprint_factor = 1.8f;         // The speed is multiplied by this while Left-Shift is held
    float turn_sensitivity = 0.004f;    // Radians of yaw per pixel of mouse movement
    float key_turn_speed = glm::radians(120.0f); // Radians per second with the arrow keys
    bool has_bounds = false;
    glm::vec2 bounds_min = glm::vec2(0.0f), bounds_max = glm::vec2(0.0f); // Allowed (x, z) area, if has_bounds
    bool enabled = true;                // Systems can turn the controls off (e.g. when the game is over)

    // Reads {"moveSpeed": 5, "sprintFactor": 1.8, "turnSensitivity": 0.004, "keyTurnSpeed": 120 (degrees/s),
    //        "boundsMin": [xmin, zmin], "boundsMax": [xmax, zmax], "enabled": true}
    void deserialize(const json& data) override {
        if(!data.is_object()) return;
        move_speed = data.value("moveSpeed", move_speed);
        sprint_factor = data.value("sprintFactor", sprint_factor);
        turn_sensitivity = data.value("turnSensitivity", turn_sensitivity);
        key_turn_speed = read_degrees(data, "keyTurnSpeed", glm::degrees(key_turn_speed));
        if(data.contains("boundsMin") && data.contains("boundsMax")) {
            has_bounds = true;
            bounds_min = data.value("boundsMin", bounds_min);
            bounds_max = data.value("boundsMax", bounds_max);
        }
        enabled = data.value("enabled", enabled);
    }
};
