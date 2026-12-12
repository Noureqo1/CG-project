#pragma once

#include <string>

#include <glm.hpp>

#include "pipeline-state.hpp"
#include "../shader/shader-program.hpp"
#include "../texture/texture2d.hpp"
#include "../texture/sampler.hpp"
#include "../deserialize-utils.hpp"

// A material combines everything needed to draw something with a certain look:
// a shader program, a pipeline state and the uniform values (and textures) the shader needs.
// Materials are assets: they are defined once in the scene file and shared by many entities.
struct Material {
    ShaderProgram* shader = nullptr;
    PipelineState pipeline_state;
    // Transparent materials are drawn after the opaque objects and the sky, sorted from far to near.
    bool transparent = false;

    virtual ~Material() = default;

    // Configures OpenGL to draw with this material: applies the pipeline state, uses the shader and sends the uniforms.
    virtual void setup() const;

    // Reads the common material data: {"shader": "<shader asset name>", "pipelineState": {...}, "transparent": false}
    virtual void deserialize(const json& data);

    // A material can only draw if its shader exists (it may be missing if the scene file named an unknown shader).
    bool is_valid() const { return shader != nullptr && shader->program != 0; }

    // Materials don't own OpenGL objects (shaders and textures are separate assets), so there is nothing to free.
    void destroy() {}
};

// A material for untextured objects: the vertex color is multiplied by a uniform "tint" color.
struct TintedMaterial : public Material {
    glm::vec4 tint = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

    void setup() const override;
    // Adds {"tint": [r, g, b, a]}
    void deserialize(const json& data) override;
};

// A material for textured objects: the texture color is multiplied by the vertex color and the tint.
// Fragments whose alpha is below alpha_threshold are discarded (useful for cut-outs such as leaves or fences).
struct TexturedMaterial : public TintedMaterial {
    Texture2D* texture = nullptr;
    Sampler* sampler = nullptr;
    float alpha_threshold = 0.0f;

    void setup() const override;
    // Adds {"texture": "<texture asset name>", "sampler": "<sampler asset name>", "alphaThreshold": 0.5}
    void deserialize(const json& data) override;
};

// Creates an empty material of the given type ("tinted" or "textured"). Returns nullptr if the type is unknown.
Material* create_material_from_type(const std::string& type);
