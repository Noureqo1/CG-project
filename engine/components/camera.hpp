#pragma once

#include <glm.hpp>

#include "../ecs/component.hpp"

enum class CameraType {
    PERSPECTIVE,
    ORTHOGRAPHIC,
};

// Marks an entity as a camera and holds the projection settings. The camera's position and orientation come from
// its entity's transform: it looks down its local -Z axis, with its local +Y axis as "up".
class CameraComponent : public Component {
public:
    CameraType camera_type = CameraType::PERSPECTIVE;
    float fov_y = glm::radians(90.0f);   // Vertical field of view (perspective only), in radians
    float orthographic_height = 2.0f;    // Height of the visible area in world units (orthographic only)
    float near = 0.01f, far = 100.0f;    // Distances of the near and far planes

    // The view matrix transforms from world space to camera (view) space.
    glm::mat4 get_view_matrix() const;

    // The projection matrix transforms from view space to clip space. The aspect ratio comes from the viewport size.
    glm::mat4 get_projection_matrix(glm::ivec2 viewport_size) const;

    // Reads {"cameraType": "perspective" | "orthographic", "fovY": degrees, "orthographicHeight": h, "near": n, "far": f}
    void deserialize(const json& data) override;
};
