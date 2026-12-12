#pragma once

#include <glm.hpp>
#include <gtc/matrix_transform.hpp>

#include "../deserialize-utils.hpp"

// The transformation of an entity relative to its parent (or to the world if it has no parent).
struct Transform {
    glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f);
    // Euler angles in radians: x = pitch (around X), y = yaw (around Y), z = roll (around Z).
    // In the scene file they are written in degrees.
    glm::vec3 rotation = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 scale = glm::vec3(1.0f, 1.0f, 1.0f);

    // Returns the matrix that transforms from this entity's local space to its parent's space: M = T * R * S.
    // Read right to left: scale first, then rotate (roll, then pitch, then yaw), then translate.
    glm::mat4 to_mat4() const {
        glm::mat4 T = glm::translate(glm::mat4(1.0f), position);
        glm::mat4 R = glm::rotate(glm::mat4(1.0f), rotation.y, glm::vec3(0.0f, 1.0f, 0.0f))
                    * glm::rotate(glm::mat4(1.0f), rotation.x, glm::vec3(1.0f, 0.0f, 0.0f))
                    * glm::rotate(glm::mat4(1.0f), rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
        glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);
        return T * R * S;
    }

    // Reads {"position": [x, y, z], "rotation": [pitch, yaw, roll] (degrees), "scale": [x, y, z] or a single number}
    void deserialize(const json& data) {
        if(!data.is_object()) return;
        position = data.value("position", position);
        rotation = read_degrees(data, "rotation", glm::degrees(rotation));
        scale = data.value("scale", scale);
    }
};
