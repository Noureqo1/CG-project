#include "free-camera-controller-system.hpp"

#include <gtc/constants.hpp>

#include "../application.hpp"
#include "../ecs/world.hpp"
#include "../components/camera.hpp"
#include "../components/free-camera-controller.hpp"

void FreeCameraControllerSystem::update(World* world, float delta_time) {
    // Find the controlled camera
    Entity* entity = nullptr;
    FreeCameraControllerComponent* controller = nullptr;
    for(Entity* candidate : world->get_entities()) {
        controller = candidate->get_component<FreeCameraControllerComponent>();
        if(controller && candidate->get_component<CameraComponent>()) {
            entity = candidate;
            break;
        }
    }
    if(!entity) return;

    Input& input = app->get_input();

    // While the left mouse button is held, the cursor is hidden and locked, and the mouse rotates the camera.
    if(input.is_mouse_button_pressed(GLFW_MOUSE_BUTTON_LEFT)) input.lock_cursor();
    else input.unlock_cursor();

    Transform& transform = entity->local_transform;
    if(input.is_cursor_locked()) {
        glm::vec2 delta = input.get_mouse_delta();
        transform.rotation.x -= delta.y * controller->rotation_sensitivity; // Moving the mouse up looks up (pitch)
        transform.rotation.y -= delta.x * controller->rotation_sensitivity; // Moving the mouse right turns right (yaw)
    }
    // Clamp the pitch so the camera never flips upside down, and wrap the yaw to stay in [0, 2pi) to keep precision.
    transform.rotation.x = glm::clamp(transform.rotation.x, -glm::half_pi<float>() * 0.99f, glm::half_pi<float>() * 0.99f);
    transform.rotation.y = glm::mod(transform.rotation.y, glm::two_pi<float>());

    // The camera's local axes in its parent's space: it looks down -Z, +X is its right and +Y its up.
    glm::mat4 matrix = transform.to_mat4();
    glm::vec3 front = glm::normalize(glm::vec3(matrix * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f)));
    glm::vec3 up = glm::normalize(glm::vec3(matrix * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f)));
    glm::vec3 right = glm::normalize(glm::vec3(matrix * glm::vec4(1.0f, 0.0f, 0.0f, 0.0f)));

    glm::vec3 speed = controller->position_sensitivity;
    if(input.is_key_pressed(GLFW_KEY_LEFT_SHIFT)) speed *= controller->speedup_factor;

    // Speeds are per second, so multiplying by delta time makes the movement independent of the frame rate.
    if(input.is_key_pressed(GLFW_KEY_W)) transform.position += front * (delta_time * speed.z);
    if(input.is_key_pressed(GLFW_KEY_S)) transform.position -= front * (delta_time * speed.z);
    if(input.is_key_pressed(GLFW_KEY_D)) transform.position += right * (delta_time * speed.x);
    if(input.is_key_pressed(GLFW_KEY_A)) transform.position -= right * (delta_time * speed.x);
    if(input.is_key_pressed(GLFW_KEY_Q)) transform.position += up * (delta_time * speed.y);
    if(input.is_key_pressed(GLFW_KEY_E)) transform.position -= up * (delta_time * speed.y);
}

void FreeCameraControllerSystem::destroy() {
    if(app) app->get_input().unlock_cursor();
}
