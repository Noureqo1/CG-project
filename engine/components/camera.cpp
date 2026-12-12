#include "camera.hpp"

#include <string>

#include <gtc/matrix_transform.hpp>

#include "../ecs/entity.hpp"

glm::mat4 CameraComponent::get_view_matrix() const {
    glm::mat4 M = owner->get_local_to_world_matrix();
    // Transform three things from the camera's local space to the world space:
    glm::vec3 eye = glm::vec3(M * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));    // the camera's position (a point, w = 1)
    glm::vec3 center = glm::vec3(M * glm::vec4(0.0f, 0.0f, -1.0f, 1.0f)); // a point one unit in front of it
    glm::vec3 up = glm::vec3(M * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f));     // its up direction (a direction, w = 0)
    return glm::lookAt(eye, center, glm::normalize(up));
}

glm::mat4 CameraComponent::get_projection_matrix(glm::ivec2 viewport_size) const {
    float aspect_ratio = viewport_size.y > 0 ? (float)viewport_size.x / (float)viewport_size.y : 1.0f;
    if(camera_type == CameraType::ORTHOGRAPHIC) {
        // The height is fixed, and the width follows the aspect ratio so objects are not stretched.
        float half_height = orthographic_height * 0.5f;
        float half_width = half_height * aspect_ratio;
        return glm::ortho(-half_width, half_width, -half_height, half_height, near, far);
    }
    return glm::perspective(fov_y, aspect_ratio, near, far);
}

void CameraComponent::deserialize(const json& data) {
    if(!data.is_object()) return;
    std::string type = data.value("cameraType", std::string("perspective"));
    camera_type = (type == "orthographic") ? CameraType::ORTHOGRAPHIC : CameraType::PERSPECTIVE;
    fov_y = read_degrees(data, "fovY", glm::degrees(fov_y));
    orthographic_height = data.value("orthographicHeight", orthographic_height);
    near = data.value("near", near);
    far = data.value("far", far);
}
