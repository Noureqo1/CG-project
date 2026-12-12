#include "material.hpp"

#include <stdio.h>

#include "../asset-loader.hpp"

void Material::setup() const {
    pipeline_state.setup();
    shader->use();
}

void Material::deserialize(const json& data) {
    if(!data.is_object()) return;
    if(data.contains("shader")) shader = AssetLoader<ShaderProgram>::get(data["shader"].get<std::string>());
    if(data.contains("pipelineState")) pipeline_state.deserialize(data["pipelineState"]);
    transparent = data.value("transparent", transparent);
}

void TintedMaterial::setup() const {
    Material::setup();
    shader->set("tint", tint);
}

void TintedMaterial::deserialize(const json& data) {
    Material::deserialize(data);
    if(!data.is_object()) return;
    tint = data.value("tint", tint);
}

void TexturedMaterial::setup() const {
    TintedMaterial::setup();
    shader->set("alphaThreshold", alpha_threshold);
    // Bind the texture and the sampler to texture unit 0, then tell the shader's sampler2D "tex" to read from unit 0.
    glActiveTexture(GL_TEXTURE0);
    if(texture) texture->bind();
    else Texture2D::unbind();
    if(sampler) sampler->bind(0);
    else Sampler::unbind(0);
    shader->set("tex", 0);
}

void TexturedMaterial::deserialize(const json& data) {
    TintedMaterial::deserialize(data);
    if(!data.is_object()) return;
    if(data.contains("texture")) texture = AssetLoader<Texture2D>::get(data["texture"].get<std::string>());
    if(data.contains("sampler")) sampler = AssetLoader<Sampler>::get(data["sampler"].get<std::string>());
    alpha_threshold = data.value("alphaThreshold", alpha_threshold);
}

Material* create_material_from_type(const std::string& type) {
    if(type == "tinted") return new TintedMaterial();
    if(type == "textured") return new TexturedMaterial();
    printf("Unknown material type \"%s\"\n", type.c_str());
    return nullptr;
}
