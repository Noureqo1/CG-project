#pragma once

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm.hpp>

// Keeps the keyboard and mouse state of the current and the previous frame, so systems can ask whether a key
// is held ("pressed") or was pressed during this frame only ("just pressed"), and how much the mouse moved.
class Input {
    GLFWwindow* window = nullptr;
    bool current_keys[GLFW_KEY_LAST + 1] = {};
    bool previous_keys[GLFW_KEY_LAST + 1] = {};
    bool current_buttons[GLFW_MOUSE_BUTTON_LAST + 1] = {};
    bool previous_buttons[GLFW_MOUSE_BUTTON_LAST + 1] = {};
    glm::vec2 mouse_position = glm::vec2(0.0f), previous_mouse_position = glm::vec2(0.0f);
    bool cursor_locked = false;

public:
    void setup(GLFWwindow* window);

    // Reads the new state from GLFW. Must be called once per frame, after glfwPollEvents.
    void update();

    bool is_key_pressed(int key) const { return current_keys[key]; }
    bool is_key_just_pressed(int key) const { return current_keys[key] && !previous_keys[key]; }
    bool is_mouse_button_pressed(int button) const { return current_buttons[button]; }

    // The cursor position in screen coordinates (origin at the top-left) and its change since the previous frame.
    glm::vec2 get_mouse_position() const { return mouse_position; }
    glm::vec2 get_mouse_delta() const { return mouse_position - previous_mouse_position; }

    // Hides the cursor and keeps it inside the window, so the mouse can rotate the camera without limits.
    void lock_cursor();
    void unlock_cursor();
    bool is_cursor_locked() const { return cursor_locked; }
};
