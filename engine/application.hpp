#pragma once

#include <string>
#include <vector>

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm.hpp>

#include "deserialize-utils.hpp"
#include "input.hpp"
#include "ecs/world.hpp"

class System;
class ForwardRenderer;

// The application opens the window, loads the scene described by the config file and runs the game loop.
// The config file has two parts:
//   "window": {"title": "...", "size": {"width": 1280, "height": 720}, "fullscreen": false}
//   "scene":  {"assets": {...}, "renderer": {...}, "systems": [...], "world": [...]}
class Application {
    json config;
    GLFWwindow* window = nullptr;
    Input input;
    World world;
    std::vector<System*> systems; // Run in the order they appear in the scene file
    ForwardRenderer* renderer = nullptr; // Runs after all the other systems
    bool reload_requested = false;       // Set by request_reload(), handled at the end of the frame

    bool load_scene(const json& scene);
    void unload_scene();
    // Saves the window's current back buffer as a PNG file.
    bool save_screenshot(const std::string& path);

public:
    explicit Application(const json& config) : config(config) {}

    // Runs the game loop until the window is closed.
    // If run_for_frames > 0, it stops after that many frames and, if screenshot_path is not empty, saves the last frame there.
    // Returns the process exit code.
    int run(int run_for_frames = 0, const std::string& screenshot_path = "");

    GLFWwindow* get_window() const { return window; }
    Input& get_input() { return input; }
    World& get_world() { return world; }

    // Asks to unload the scene and load it again from the config file (e.g. to restart a game).
    // It happens at the end of the current frame, not immediately: the system asking for it is still running,
    // and unloading the scene deletes the systems and entities.
    void request_reload() { reload_requested = true; }

    // The size of the window's framebuffer in pixels (use it for the viewport and the aspect ratio).
    glm::ivec2 get_framebuffer_size() const {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        return glm::ivec2(width, height);
    }
};
