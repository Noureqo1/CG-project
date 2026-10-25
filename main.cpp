#include <stdio.h>
#include <vector>
#include <random>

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

// The number of shapes (one per team member). These are the objects that fall from the top of the window.
#define SHAPE_COUNT 3

// The basket: its half-width and half-height in pixels, and the fixed y of its center
#define BASKET_HALF_W 100.0f
#define BASKET_HALF_H 15.0f
#define BASKET_Y 40.0f

// The falling shapes: their size on screen in pixels (their radius, since shapes have a radius of about 1),
// their falling speed in pixels per second, and the time between two spawns in seconds
#define FALL_SIZE 40.0f
#define FALL_SPEED 200.0f
#define SPAWN_INTERVAL 1.0f

// A shape that is falling from the top of the window
struct FallingShape {
    glm::vec2 position; // The center of the shape in window coordinates (origin at the bottom-left, y-up)
    int shape;          // Which mesh to draw (an index into the shapes array)
};

// Called by GLFW whenever a key is pressed, repeated or released
static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if(action != GLFW_PRESS) return;
    if(key == GLFW_KEY_ESCAPE) {
        // ESC quits the application
        glfwSetWindowShouldClose(window, GLFW_TRUE);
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
    GLFWwindow* window = glfwCreateWindow(WINDOW_W, WINDOW_H, "Phase 2 - Catch the Shapes", NULL, NULL);
    if(!window) {
        printf("Failed to create Window\n");
        glfwTerminate();
        return 1;
    }
    // The window must stay wider than the basket and the falling shapes, otherwise their allowed x ranges would be empty.
    glfwSetWindowSizeLimits(window, 400, 300, GLFW_DONT_CARE, GLFW_DONT_CARE);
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

    // Create the meshes (buffers & VAOs) once. Every falling shape reuses one of these meshes, it only gets a different model matrix.
    Mesh shapes[SHAPE_COUNT] = {
        create_star_mesh(),
        create_heart_mesh(),
        create_smiley_mesh(),
    };
    Mesh basket = create_basket_mesh();

    // ---------------------------------------- Game State ----------------------------------------
    // The shapes that are currently falling. A vector grows as needed, so there is no fixed limit on their number.
    std::vector<FallingShape> falling;
    int score = 0;
    float spawn_timer = 0.0f; // The time (in seconds) accumulated since the last spawn

    // The random number generator used to pick the x position and the type of each new shape
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> random_shape(0, SHAPE_COUNT - 1);

    double last_time = glfwGetTime();

    // ---------------------------------------- Game Loop ----------------------------------------
    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // Delta time: the time (in seconds) that passed since the previous frame. Multiplying speeds by it makes
        // movement depend on real time instead of on the number of frames, so it is the same at any frame rate.
        // It is computed before the minimized check, so the game pauses (instead of jumping) while minimized.
        double current_time = glfwGetTime();
        float delta_time = (float)(current_time - last_time);
        last_time = current_time;

        // The framebuffer size is in pixels (used for the viewport), while the window size is in screen
        // coordinates, which is the same space as the cursor position. They differ on high-DPI displays.
        int framebuffer_width, framebuffer_height, window_width, window_height;
        glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
        glfwGetWindowSize(window, &window_width, &window_height);
        if(framebuffer_width == 0 || framebuffer_height == 0 || window_width == 0 || window_height == 0) {
            continue; // The window is minimized
        }

        // ---------------- Basket ----------------
        // The basket follows the mouse on the x-axis only. Clamping its center keeps it fully inside the window,
        // even when the mouse is at the edge or outside the window. Its y never changes.
        double mouse_x, mouse_y;
        glfwGetCursorPos(window, &mouse_x, &mouse_y);
        float basket_x = glm::clamp((float)mouse_x, BASKET_HALF_W, window_width - BASKET_HALF_W);
        glm::vec2 basket_position = glm::vec2(basket_x, BASKET_Y);

        // ---------------- Spawning ----------------
        // Every SPAWN_INTERVAL seconds, a new shape appears at a random x at the top of the window.
        // We subtract the interval (instead of resetting the timer to 0) so the leftover time is not lost.
        spawn_timer += delta_time;
        while(spawn_timer >= SPAWN_INTERVAL) {
            spawn_timer -= SPAWN_INTERVAL;
            // The center is kept FALL_SIZE away from the edges, so the whole shape starts inside the window.
            std::uniform_real_distribution<float> random_x(FALL_SIZE, window_width - FALL_SIZE);
            falling.push_back({ glm::vec2(random_x(rng), window_height - FALL_SIZE), random_shape(rng) });
        }

        // ---------------- Falling, Catching & Game Over ----------------
        for(auto it = falling.begin(); it != falling.end(); ) {
            // Fall straight down at a constant speed (pixels per second)
            it->position.y -= FALL_SPEED * delta_time;

            // Overlap test between two axis-aligned boxes: they overlap only if they overlap on both the x and the y axes.
            // On each axis, the distance between the centers must be less than the sum of the half-sizes.
            glm::vec2 distance = glm::abs(it->position - basket_position);
            if(distance.x < FALL_SIZE + BASKET_HALF_W && distance.y < FALL_SIZE + BASKET_HALF_H) {
                // Caught: remove the shape. Since it is removed right away, the score is printed only once.
                score++;
                printf("Score: %d\n", score);
                it = falling.erase(it);
                continue;
            }

            // The shape has fully left the window from the bottom when its top edge is below y = 0.
            if(it->position.y + FALL_SIZE < 0.0f) {
                printf("Game Over! Final score: %d\n", score);
                // End the game loop; the clean-up code after the loop will run.
                glfwSetWindowShouldClose(window, GLFW_TRUE);
                break;
            }

            ++it;
        }

        // ---------------- Rendering ----------------
        glViewport(0, 0, framebuffer_width, framebuffer_height);

        // Clear the window
        glClearColor(0.12f, 0.12f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // The projection maps window coordinates to clip space with the origin at the bottom-left and the y-axis pointing up.
        glm::mat4 P = glm::ortho(0.0f, (float)window_width, 0.0f, (float)window_height);

        glUseProgram(shader.program);
        glUniform4f(shader.get_uniform_location("tint"), 1.0f, 1.0f, 1.0f, 1.0f);
        GLint mvp_location = shader.get_uniform_location("MVP");

        // Draw the basket: scale the unit rectangle to the basket size, then move it to its position.
        glm::mat4 M = glm::translate(glm::mat4(1.0f), glm::vec3(basket_position, 0.0f))
                    * glm::scale(glm::mat4(1.0f), glm::vec3(BASKET_HALF_W, BASKET_HALF_H, 1.0f));
        glm::mat4 MVP = P * M;
        glUniformMatrix4fv(mvp_location, 1, GL_FALSE, &MVP[0][0]);
        basket.draw();

        // Draw the falling shapes: scale each one from its unit size to pixels, then move it to its position.
        for(const FallingShape& shape : falling) {
            M = glm::translate(glm::mat4(1.0f), glm::vec3(shape.position, 0.0f)) * glm::scale(glm::mat4(1.0f), glm::vec3(FALL_SIZE));
            MVP = P * M;
            glUniformMatrix4fv(mvp_location, 1, GL_FALSE, &MVP[0][0]);
            shapes[shape.shape].draw();
        }

        // Swap the front and back buffers to show what we drew this frame.
        glfwSwapBuffers(window);
    }

    // ---------------------------------------- Clean up ----------------------------------------
    for(Mesh& mesh : shapes) mesh.destroy();
    basket.destroy();
    shader.destroy();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
