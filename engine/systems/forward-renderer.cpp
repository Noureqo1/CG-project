#include "forward-renderer.hpp"

#include <stdio.h>
#include <algorithm>
#include <string>

#include <GLFW/glfw3.h>
#include <gtc/matrix_transform.hpp>

#include "../application.hpp"
#include "../asset-loader.hpp"
#include "../ecs/world.hpp"
#include "../components/camera.hpp"
#include "../components/mesh-renderer.hpp"
#include "../mesh/mesh.hpp"
#include "../mesh/mesh-utils.hpp"
#include "../material/material.hpp"
#include "../shader/shader-program.hpp"
#include "../texture/texture2d.hpp"
#include "../texture/sampler.hpp"

#define DEFAULT_POSTPROCESS_VS "assets/shaders/fullscreen.vert"

void ForwardRenderer::setup(Application* app, const json& config) {
    this->app = app;
    if(!config.is_object()) return;

    clear_color = config.value("clearColor", clear_color);

    // ---------------- Sky ----------------
    if(config.contains("sky")) {
        const json& sky = config["sky"];
        if(sky.contains("material")) sky_material = AssetLoader<Material>::get(sky["material"].get<std::string>());
        if(sky.contains("mesh")) {
            sky_mesh = AssetLoader<Mesh>::get(sky["mesh"].get<std::string>());
        } else {
            sky_mesh = mesh_utils::create_builtin("sphere");
            owns_sky_mesh = true;
        }
    }

    // ---------------- Post-processing ----------------
    if(config.contains("postprocess")) {
        for(const json& effect_data : config["postprocess"]) {
            PostprocessEffect effect;
            effect.shader = new ShaderProgram();
            std::string vs = effect_data.value("vs", std::string(DEFAULT_POSTPROCESS_VS));
            std::string fs = effect_data.value("fs", std::string(""));
            if(!effect.shader->create(vs, fs)) {
                printf("Post-processing effect \"%s\" is skipped\n", fs.c_str());
                delete effect.shader;
                continue;
            }
            effect.uniforms = effect_data.value("uniforms", json::object());
            effects.push_back(effect);
        }
    }

    if(!effects.empty()) {
        glGenFramebuffers(2, framebuffers);
        glGenVertexArrays(1, &empty_vao);
        // The post-processing sampler reads exactly one texel per pixel, without mipmaps, and clamps at the borders
        // (so effects that sample outside the image, like chromatic aberration, repeat the edge instead of wrapping).
        postprocess_sampler = new Sampler();
        postprocess_sampler->create();
        postprocess_sampler->set(GL_TEXTURE_MIN_FILTER, (GLint)GL_LINEAR);
        postprocess_sampler->set(GL_TEXTURE_MAG_FILTER, (GLint)GL_LINEAR);
        postprocess_sampler->set(GL_TEXTURE_WRAP_S, (GLint)GL_CLAMP_TO_EDGE);
        postprocess_sampler->set(GL_TEXTURE_WRAP_T, (GLint)GL_CLAMP_TO_EDGE);
        create_render_targets(app->get_framebuffer_size());
    }
}

void ForwardRenderer::create_render_targets(glm::ivec2 size) {
    destroy_render_targets();
    target_size = size;
    depth_target = texture_utils::empty(GL_DEPTH_COMPONENT24, size);
    for(int i = 0; i < 2; i++) {
        color_targets[i] = texture_utils::empty(GL_RGBA8, size);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffers[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_targets[i]->name, 0);
        // Only the first framebuffer (where the scene is drawn) needs a depth buffer; the effects don't use depth testing.
        if(i == 0) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_target->name, 0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            printf("Post-processing framebuffer %d is incomplete\n", i);
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ForwardRenderer::destroy_render_targets() {
    for(Texture2D*& target : color_targets) {
        if(target) { target->destroy(); delete target; target = nullptr; }
    }
    if(depth_target) { depth_target->destroy(); delete depth_target; depth_target = nullptr; }
}

void ForwardRenderer::update(World* world, float delta_time) {
    // ---------------- 1. Collect the camera and the render commands ----------------
    CameraComponent* camera = nullptr;
    opaque_commands.clear();
    transparent_commands.clear();
    for(Entity* entity : world->get_entities()) {
        if(!camera) camera = entity->get_component<CameraComponent>();
        MeshRendererComponent* renderer = entity->get_component<MeshRendererComponent>();
        if(!renderer || !renderer->mesh || !renderer->material || !renderer->material->is_valid()) continue;
        RenderCommand command;
        command.local_to_world = entity->get_local_to_world_matrix();
        command.center = glm::vec3(command.local_to_world * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
        command.mesh = renderer->mesh;
        command.material = renderer->material;
        if(command.material->transparent) transparent_commands.push_back(command);
        else opaque_commands.push_back(command);
    }

    glm::ivec2 size = app->get_framebuffer_size();
    bool postprocess = !effects.empty();

    // If the window was resized, the post-processing textures must be recreated with the new size.
    if(postprocess && size != target_size) create_render_targets(size);

    // ---------------- 2. Clear ----------------
    // With post-processing, the scene is drawn into our own framebuffer instead of the window.
    glBindFramebuffer(GL_FRAMEBUFFER, postprocess ? framebuffers[0] : 0);
    glViewport(0, 0, size.x, size.y);
    // The color and depth masks also apply to glClear, and a material may have disabled them, so we enable them first.
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glClearColor(clear_color.r, clear_color.g, clear_color.b, clear_color.a);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if(!camera) {
        if(!warned_no_camera) printf("The world has no camera, nothing will be drawn\n");
        warned_no_camera = true;
    } else {
        glm::mat4 view = camera->get_view_matrix();
        glm::mat4 VP = camera->get_projection_matrix(size) * view;

        // The camera's position and forward direction in world space (inverse of the view matrix = camera-to-world).
        glm::mat4 camera_to_world = glm::inverse(view);
        glm::vec3 eye = glm::vec3(camera_to_world * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
        glm::vec3 forward = glm::normalize(glm::vec3(camera_to_world * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f)));

        // ---------------- 3. Sort ----------------
        // The depth of an object is the distance from the camera to its center, measured along the forward direction.
        auto depth = [&](const RenderCommand& command) { return glm::dot(command.center - eye, forward); };
        // Opaque: near to far. Not needed for correctness (the depth test handles it), but near objects then hide
        // far fragments before their fragment shader runs (early depth test), which saves work.
        std::sort(opaque_commands.begin(), opaque_commands.end(), [&](const RenderCommand& a, const RenderCommand& b) {
            return depth(a) < depth(b);
        });
        // Transparent: far to near. Blending mixes each object with what is already behind it, so what is behind
        // must be drawn first ("painter's algorithm").
        std::sort(transparent_commands.begin(), transparent_commands.end(), [&](const RenderCommand& a, const RenderCommand& b) {
            return depth(a) > depth(b);
        });

        auto draw = [&](const RenderCommand& command) {
            command.material->setup();
            command.material->shader->set("MVP", VP * command.local_to_world);
            command.mesh->draw();
        };

        // ---------------- 4. Opaque objects ----------------
        for(const RenderCommand& command : opaque_commands) draw(command);

        // ---------------- 5. Sky ----------------
        if(sky_mesh && sky_material && sky_material->is_valid()) {
            // The sky sphere is centered on the camera, so it never gets closer however far the camera moves.
            // Its size does not matter for the depth (see below); it only has to be bigger than the near plane.
            float radius = (camera->near + camera->far) * 0.5f;
            glm::mat4 M = glm::translate(glm::mat4(1.0f), eye) * glm::scale(glm::mat4(1.0f), glm::vec3(radius));
            // This matrix replaces z by w after the projection, so after the perspective divide z/w = 1:
            // every sky fragment is exactly on the far plane. With the depth function GL_LEQUAL (set in the sky
            // material), the sky is only drawn where the depth buffer still holds the cleared value 1, i.e. behind
            // everything. GLM matrices are column-major: this sets the 3rd row to (0, 0, 0, 1).
            glm::mat4 always_behind = glm::mat4(
                1.0f, 0.0f, 0.0f, 0.0f,
                0.0f, 1.0f, 0.0f, 0.0f,
                0.0f, 0.0f, 0.0f, 0.0f,
                0.0f, 0.0f, 1.0f, 1.0f
            );
            sky_material->setup();
            sky_material->shader->set("MVP", always_behind * VP * M);
            sky_mesh->draw();
        }

        // ---------------- 6. Transparent objects ----------------
        for(const RenderCommand& command : transparent_commands) draw(command);
    }

    // ---------------- 7. Post-processing ----------------
    if(postprocess) {
        // The effects only draw a fullscreen triangle: no culling, depth testing or blending.
        glDisable(GL_CULL_FACE);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glBindVertexArray(empty_vao);

        for(size_t i = 0; i < effects.size(); i++) {
            // Effect i reads color_targets[i % 2] and writes to the other framebuffer, or to the window if it is the last one.
            int source = (int)(i % 2);
            bool last = (i + 1 == effects.size());
            glBindFramebuffer(GL_FRAMEBUFFER, last ? 0 : framebuffers[1 - source]);
            glViewport(0, 0, size.x, size.y);

            ShaderProgram* shader = effects[i].shader;
            shader->use();
            // Unit 0: the image to process. Unit 1: the scene's depth (for effects such as fog).
            glActiveTexture(GL_TEXTURE0);
            color_targets[source]->bind();
            postprocess_sampler->bind(0);
            shader->set("tex", 0);
            glActiveTexture(GL_TEXTURE1);
            depth_target->bind();
            postprocess_sampler->bind(1);
            shader->set("depth_tex", 1);
            shader->set("screen_size", glm::vec2(size));
            shader->set("time", (float)glfwGetTime());
            shader->set_from_json(effects[i].uniforms);

            // 3 vertices made up by the vertex shader from gl_VertexID: one triangle that covers the whole screen.
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }

        glBindVertexArray(0);
        glActiveTexture(GL_TEXTURE1);
        Texture2D::unbind();
        Sampler::unbind(1);
        glActiveTexture(GL_TEXTURE0);
    }
}

void ForwardRenderer::destroy() {
    if(owns_sky_mesh && sky_mesh) {
        sky_mesh->destroy();
        delete sky_mesh;
    }
    sky_mesh = nullptr;

    for(PostprocessEffect& effect : effects) {
        effect.shader->destroy();
        delete effect.shader;
    }
    effects.clear();

    destroy_render_targets();
    if(framebuffers[0]) glDeleteFramebuffers(2, framebuffers);
    framebuffers[0] = framebuffers[1] = 0;
    if(empty_vao) glDeleteVertexArrays(1, &empty_vao);
    empty_vao = 0;
    if(postprocess_sampler) {
        postprocess_sampler->destroy();
        delete postprocess_sampler;
        postprocess_sampler = nullptr;
    }
}
