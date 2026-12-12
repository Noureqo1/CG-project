#pragma once

#include <vector>

#include <glad/gl.h>
#include <glm.hpp>

#include "system.hpp"

struct Mesh;
struct Material;
struct ShaderProgram;
struct Texture2D;
struct Sampler;

// Everything needed to draw one entity: computed once per frame from the entities with a MeshRendererComponent.
struct RenderCommand {
    glm::mat4 local_to_world;
    glm::vec3 center; // The entity's origin in world space, used to sort the commands by distance
    Mesh* mesh;
    Material* material;
};

// One post-processing pass: a fullscreen shader that reads the previous image and writes a new one.
struct PostprocessEffect {
    ShaderProgram* shader = nullptr; // Owned by the renderer
    json uniforms;                   // Extra uniform values from the scene file, e.g. {"strength": 0.5}
};

// The forward renderer draws the world in this order:
//   1. the opaque objects (sorted near to far, so the depth test can skip hidden fragments early),
//   2. the sky (only where nothing opaque was drawn),
//   3. the transparent objects, sorted far to near so that blending composes them correctly,
//   4. the post-processing effects, if any: the scene is drawn into an offscreen framebuffer,
//      then each effect draws a fullscreen triangle that reads the previous image.
// It is configured by the scene file's "renderer" object:
//   {"clearColor": [r, g, b, a],
//    "sky": {"mesh": "<mesh asset, default builtin sphere>", "material": "<material asset>"},
//    "postprocess": [{"vs": "<optional vertex shader>", "fs": "<fragment shader path>", "uniforms": {...}}, ...]}
class ForwardRenderer : public System {
    Application* app = nullptr;
    glm::vec4 clear_color = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

    // The sky
    Mesh* sky_mesh = nullptr;
    bool owns_sky_mesh = false; // True if we created the default sphere ourselves (then we must destroy it)
    Material* sky_material = nullptr;

    // Post-processing: two framebuffers that we draw into in turns ("ping-pong"), each with a color texture.
    // The first one also has a depth texture, used while drawing the scene.
    std::vector<PostprocessEffect> effects;
    GLuint framebuffers[2] = {0, 0};
    Texture2D* color_targets[2] = {nullptr, nullptr};
    Texture2D* depth_target = nullptr;
    Sampler* postprocess_sampler = nullptr;
    GLuint empty_vao = 0; // OpenGL needs a VAO bound to draw, even when the vertex shader makes up the vertices
    glm::ivec2 target_size = glm::ivec2(0, 0);

    // Reused every frame to avoid allocating memory
    std::vector<RenderCommand> opaque_commands, transparent_commands;
    bool warned_no_camera = false;

    // (Re)creates the post-processing textures with the given size.
    void create_render_targets(glm::ivec2 size);
    void destroy_render_targets();

public:
    void setup(Application* app, const json& config) override;
    // Draws one frame of the world.
    void update(World* world, float delta_time) override;
    void destroy() override;
};
