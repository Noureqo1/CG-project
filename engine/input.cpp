#include "input.hpp"

void Input::setup(GLFWwindow* window) {
    this->window = window;
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    mouse_position = previous_mouse_position = glm::vec2((float)x, (float)y);
}

void Input::update() {
    // GLFW_KEY_SPACE (32) is the first valid key code.
    for(int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; key++) {
        previous_keys[key] = current_keys[key];
        current_keys[key] = glfwGetKey(window, key) == GLFW_PRESS;
    }
    for(int button = 0; button <= GLFW_MOUSE_BUTTON_LAST; button++) {
        previous_buttons[button] = current_buttons[button];
        current_buttons[button] = glfwGetMouseButton(window, button) == GLFW_PRESS;
    }
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    previous_mouse_position = mouse_position;
    mouse_position = glm::vec2((float)x, (float)y);
}

void Input::lock_cursor() {
    if(cursor_locked) return;
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    cursor_locked = true;
    // Changing the cursor mode can move the reported cursor position, so we restart the delta from here
    // (otherwise the camera would jump on the first frame).
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    mouse_position = previous_mouse_position = glm::vec2((float)x, (float)y);
}

void Input::unlock_cursor() {
    if(!cursor_locked) return;
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    cursor_locked = false;
}
