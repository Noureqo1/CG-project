#include "character-controller-system.hpp"

#include <gtc/constants.hpp>

#include "../application.hpp"
#include "../ecs/world.hpp"
#include "../components/character-controller.hpp"

void CharacterControllerSystem::update(World* world, float delta_time) {
    Input& input = app->get_input();
    bool any_enabled = false;

    for(Entity* entity : world->get_entities()) {
        CharacterControllerComponent* controller = entity->get_component<CharacterControllerComponent>();
        if(!controller || !controller->enabled) continue;
        any_enabled = true;

        Transform& transform = entity->local_transform;

        // Turning: the mouse while the left button is held (the cursor is hidden and locked, as in the free camera),
        // or the arrow keys. Only the yaw changes, so the character always stands upright.
        if(input.is_mouse_button_pressed(GLFW_MOUSE_BUTTON_LEFT)) input.lock_cursor();
        else input.unlock_cursor();
        if(input.is_cursor_locked()) transform.rotation.y -= input.get_mouse_delta().x * controller->turn_sensitivity;
        if(input.is_key_pressed(GLFW_KEY_LEFT)) transform.rotation.y += controller->key_turn_speed * delta_time;
        if(input.is_key_pressed(GLFW_KEY_RIGHT)) transform.rotation.y -= controller->key_turn_speed * delta_time;
        transform.rotation.y = glm::mod(transform.rotation.y, glm::two_pi<float>());

        // The character's front (-Z) and right (+X) axes after the yaw rotation Ry: they stay in the X-Z plane.
        float yaw = transform.rotation.y;
        glm::vec3 front(-glm::sin(yaw), 0.0f, -glm::cos(yaw));
        glm::vec3 right(glm::cos(yaw), 0.0f, -glm::sin(yaw));

        glm::vec3 direction(0.0f);
        if(input.is_key_pressed(GLFW_KEY_W) || input.is_key_pressed(GLFW_KEY_UP)) direction += front;
        if(input.is_key_pressed(GLFW_KEY_S) || input.is_key_pressed(GLFW_KEY_DOWN)) direction -= front;
        if(input.is_key_pressed(GLFW_KEY_D)) direction += right;
        if(input.is_key_pressed(GLFW_KEY_A)) direction -= right;
        // Normalized, so walking diagonally (W + D) is not faster than walking straight.
        if(direction != glm::vec3(0.0f)) {
            float speed = controller->move_speed;
            if(input.is_key_pressed(GLFW_KEY_LEFT_SHIFT)) speed *= controller->sprint_factor;
            transform.position += glm::normalize(direction) * (speed * delta_time);
        }

        if(controller->has_bounds) {
            transform.position.x = glm::clamp(transform.position.x, controller->bounds_min.x, controller->bounds_max.x);
            transform.position.z = glm::clamp(transform.position.z, controller->bounds_min.y, controller->bounds_max.y);
        }
    }

    // With no character to control (e.g. the game is over), give the cursor back.
    if(!any_enabled) input.unlock_cursor();
}

void CharacterControllerSystem::destroy() {
    if(app) app->get_input().unlock_cursor();
}
