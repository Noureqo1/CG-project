#include <stdio.h>

// We must include GLAD before GLFW, otherwise GLFW may include its own version of some OpenGL functions
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>

#include "mesh.hpp"
#include "shader.hpp"
#include "shapes/shapes.hpp"

// The window dimensions
#define WINDOW_W 1280
#define WINDOW_H 720

// The number of shapes (one per team member) and the size of a shape on screen in pixels (its radius)
#define SHAPE_COUNT 3
#define SHAPE_SIZE 80.0f

// The index of the shape that is currently selected (changed using the number keys)
static int current_shape = 0;

// Called by GLFW whenever a key is pressed, repeated or released
static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if(action != GLFW_PRESS) return;
    if(key == GLFW_KEY_ESCAPE) {
        // ESC quits the application
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if(key >= GLFW_KEY_1 && key < GLFW_KEY_1 + SHAPE_COUNT) {
        // Keys 1..N select the corresponding shape
        current_shape = key - GLFW_KEY_1;
    }
}

int main(int argc, char** argv) {
    // ---------------------------------------- Startup & Initialization ----------------------------------------
    if(!glfwInit()) {
       printf("Failed to initialize GLFW\n");
       return 1;
    }

    // Here, we tell GLFW that we want to use OpenGL 3.3 and the core profile.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    GLFWwindow* window = glfwCreateWindow(WINDOW_W, WINDOW_H, "Phase 1", NULL, NULL);
    if(!window) {
        printf("Failed to create Window\n");
        glfwTerminate();
        return 1;
    }
    // Make the window's context current so that all the upcoming OpenGL calls are directed to it.
    glfwMakeContextCurrent(window);

    // Load the OpenGL function pointers using GLAD.
    if(!gladLoadGL(glfwGetProcAddress)) {
        printf("Failed to initialize GLAD\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    glfwSetKeyCallback(window, key_callback);

    // Load the shader program.
    Shader shader;
    shader.create("../shaders/main.vert", "../shaders/main.frag");
    if(!shader.program) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // Create the meshes (buffers & VAOs) for all the team's shapes. Key i+1 selects shapes[i].
    Mesh shapes[SHAPE_COUNT] = {
        create_star_mesh(),
        create_heart_mesh(),
        create_smiley_mesh(),
    };

    // ---------------------------------------- Game Loop ----------------------------------------
    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // The framebuffer size is in pixels (used for the viewport), while the window size is in screen
        // coordinates, which is the same space as the cursor position. They differ on high-DPI displays.
        int framebuffer_width, framebuffer_height, window_width, window_height;
        glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
        glfwGetWindowSize(window, &window_width, &window_height);
        if(framebuffer_width == 0 || framebuffer_height == 0 || window_width == 0 || window_height == 0) {
            continue; // The window is minimized
        }

        glViewport(0, 0, framebuffer_width, framebuffer_height);

        // Clear the window
        glClearColor(0.12f, 0.12f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // The projection maps window coordinates to clip space with the origin at the bottom-left and the y-axis pointing up.
        glm::mat4 P = glm::ortho(0.0f, (float)window_width, 0.0f, (float)window_height);

        // The cursor position has its origin at the top-left with y pointing down, so we flip y.
        double mouse_x, mouse_y;
        glfwGetCursorPos(window, &mouse_x, &mouse_y);
        glm::vec3 mouse = glm::vec3((float)mouse_x, (float)(window_height - mouse_y), 0.0f);

        // Move the shape to the mouse position and scale it from its unit size to pixels
        glm::mat4 M = glm::translate(glm::mat4(1.0f), mouse) * glm::scale(glm::mat4(1.0f), glm::vec3(SHAPE_SIZE));
        glm::mat4 MVP = P * M;

        glUseProgram(shader.program);
        glUniformMatrix4fv(shader.get_uniform_location("MVP"), 1, GL_FALSE, &MVP[0][0]);
        glUniform4f(shader.get_uniform_location("tint"), 1.0f, 1.0f, 1.0f, 1.0f);
        shapes[current_shape].draw();

        // Swap the front and back buffers to show what we drew this frame.
        glfwSwapBuffers(window);
    }

    // ---------------------------------------- Clean up ----------------------------------------
    for(Mesh& mesh : shapes) mesh.destroy();
    shader.destroy();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
