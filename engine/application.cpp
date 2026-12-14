#include "application.hpp"

#include <stdio.h>

#include <stb/stb_image_write.h>

#include "asset-loader.hpp"
#include "systems/system.hpp"
#include "systems/forward-renderer.hpp"

int Application::run(int run_for_frames, const std::string& screenshot_path) {
    // ---------------------------------------- Window & OpenGL context ----------------------------------------
    if(!glfwInit()) {
        printf("Failed to initialize GLFW\n");
        return 1;
    }

    json window_config = config.value("window", json::object());
    std::string title = window_config.value("title", std::string("Game Engine"));
    json size = window_config.value("size", json::object());
    int width = size.value("width", 1280), height = size.value("height", 720);
    bool fullscreen = window_config.value("fullscreen", false);

    // OpenGL 3.3 core profile, as in the labs
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    window = glfwCreateWindow(width, height, title.c_str(), fullscreen ? glfwGetPrimaryMonitor() : nullptr, nullptr);
    if(!window) {
        printf("Failed to create Window\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    if(!gladLoadGL(glfwGetProcAddress)) {
        printf("Failed to initialize GLAD\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    glfwSwapInterval(1); // Wait for the monitor's refresh (vsync)
    input.setup(window);

    // ---------------------------------------- Scene ----------------------------------------
    int exit_code = 0;
    if(!load_scene(config.value("scene", json::object()))) {
        exit_code = 1;
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    // ---------------------------------------- Game loop ----------------------------------------
    double last_time = glfwGetTime();
    int frame = 0;
    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        input.update();

        // Delta time: the time (in seconds) since the previous frame, so movement depends on time and not on the frame rate.
        double current_time = glfwGetTime();
        float delta_time = (float)(current_time - last_time);
        last_time = current_time;

        if(input.is_key_just_pressed(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(window, GLFW_TRUE);

        // Skip the frame while the window is minimized (its framebuffer has a size of 0).
        glm::ivec2 framebuffer_size = get_framebuffer_size();
        if(framebuffer_size.x == 0 || framebuffer_size.y == 0) continue;

        // Update the logic, then draw.
        for(System* system : systems) system->update(&world, delta_time);
        renderer->update(&world, delta_time);
        // Entities removed during this frame are deleted now that no system is looping over them.
        world.delete_marked_entities();

        // A reload requested during this frame is done now that no system is running.
        if(reload_requested) {
            reload_requested = false;
            unload_scene();
            if(!load_scene(config.value("scene", json::object()))) {
                exit_code = 1;
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
            // Loading takes time; don't count it in the next frame's delta time.
            last_time = glfwGetTime();
        }

        frame++;
        if(run_for_frames > 0 && frame >= run_for_frames) {
            if(!screenshot_path.empty() && !save_screenshot(screenshot_path)) exit_code = 1;
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        glfwSwapBuffers(window);
    }

    // ---------------------------------------- Clean up ----------------------------------------
    unload_scene();
    glfwDestroyWindow(window);
    glfwTerminate();
    return exit_code;
}

bool Application::load_scene(const json& scene) {
    // The scene file is read with the json library, which throws an exception if a value has the wrong type
    // (e.g. a string where a number is expected). We report it instead of crashing.
    try {
        // The assets first, since the components, systems and renderer refer to them by name.
        if(scene.contains("assets")) deserialize_all_assets(scene["assets"]);
        if(scene.contains("world")) world.deserialize(scene["world"]);

        if(scene.contains("systems")) {
            for(const json& system_config : scene["systems"]) {
                System* system = create_system(system_config.value("type", std::string("")));
                if(!system) continue;
                system->setup(this, system_config);
                systems.push_back(system);
            }
        }

        renderer = new ForwardRenderer();
        renderer->setup(this, scene.value("renderer", json::object()));
    } catch(const json::exception& error) {
        printf("Error in the scene file: %s\n", error.what());
        return false;
    }
    return true;
}

void Application::unload_scene() {
    for(System* system : systems) {
        system->destroy();
        delete system;
    }
    systems.clear();
    if(renderer) {
        renderer->destroy();
        delete renderer;
        renderer = nullptr;
    }
    world.clear();
    clear_all_assets();
}

bool Application::save_screenshot(const std::string& path) {
    glm::ivec2 size = get_framebuffer_size();
    std::vector<unsigned char> pixels(size.x * size.y * 4);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, size.x, size.y, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    // OpenGL's first row is the bottom one, but image files start with the top row.
    stbi_flip_vertically_on_write(1);
    if(!stbi_write_png(path.c_str(), size.x, size.y, 4, pixels.data(), size.x * 4)) {
        printf("Failed to save the screenshot to \"%s\"\n", path.c_str());
        return false;
    }
    printf("Saved a screenshot to \"%s\"\n", path.c_str());
    return true;
}
