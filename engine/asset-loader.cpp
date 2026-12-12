#include "asset-loader.hpp"

#include "shader/shader-program.hpp"
#include "texture/texture2d.hpp"
#include "texture/sampler.hpp"
#include "mesh/mesh.hpp"
#include "mesh/mesh-utils.hpp"
#include "material/material.hpp"

// "shaders": {"name": {"vs": "path.vert", "fs": "path.frag"}, ...}
template<>
void AssetLoader<ShaderProgram>::deserialize(const json& data) {
    if(!data.is_object()) return;
    for(auto& [name, description] : data.items()) {
        ShaderProgram* shader = new ShaderProgram();
        if(!shader->deserialize(description)) printf("Shader \"%s\" could not be created\n", name.c_str());
        // Even a failed shader is added, so materials that use it get an invalid shader instead of a missing asset.
        add(name, shader);
    }
}

// "textures": {"name": "path.png", ...}
template<>
void AssetLoader<Texture2D>::deserialize(const json& data) {
    if(!data.is_object()) return;
    for(auto& [name, path] : data.items()) {
        Texture2D* texture = texture_utils::load_image(path.get<std::string>());
        if(texture) add(name, texture);
    }
}

// "samplers": {"name": {"MIN_FILTER": "GL_LINEAR", ...}, ...}
template<>
void AssetLoader<Sampler>::deserialize(const json& data) {
    if(!data.is_object()) return;
    for(auto& [name, description] : data.items()) {
        Sampler* sampler = new Sampler();
        sampler->deserialize(description);
        add(name, sampler);
    }
}

// "meshes": {"name": "path.obj" or "builtin:sphere", ...}
template<>
void AssetLoader<Mesh>::deserialize(const json& data) {
    if(!data.is_object()) return;
    for(auto& [name, value] : data.items()) {
        Mesh* mesh = mesh_utils::load(value.get<std::string>());
        if(mesh) add(name, mesh);
    }
}

// "materials": {"name": {"type": "tinted" | "textured", ...}, ...}
template<>
void AssetLoader<Material>::deserialize(const json& data) {
    if(!data.is_object()) return;
    for(auto& [name, description] : data.items()) {
        Material* material = create_material_from_type(description.value("type", std::string("")));
        if(!material) continue;
        material->deserialize(description);
        add(name, material);
    }
}

void deserialize_all_assets(const json& assets) {
    if(!assets.is_object()) return;
    if(assets.contains("shaders")) AssetLoader<ShaderProgram>::deserialize(assets["shaders"]);
    if(assets.contains("textures")) AssetLoader<Texture2D>::deserialize(assets["textures"]);
    if(assets.contains("samplers")) AssetLoader<Sampler>::deserialize(assets["samplers"]);
    if(assets.contains("meshes")) AssetLoader<Mesh>::deserialize(assets["meshes"]);
    if(assets.contains("materials")) AssetLoader<Material>::deserialize(assets["materials"]);
}

void clear_all_assets() {
    AssetLoader<Material>::clear();
    AssetLoader<Mesh>::clear();
    AssetLoader<Sampler>::clear();
    AssetLoader<Texture2D>::clear();
    AssetLoader<ShaderProgram>::clear();
}
