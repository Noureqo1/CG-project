#include "mesh-renderer.hpp"

#include <string>

#include "../asset-loader.hpp"
#include "../mesh/mesh.hpp"
#include "../material/material.hpp"

void MeshRendererComponent::deserialize(const json& data) {
    if(!data.is_object()) return;
    if(data.contains("mesh")) mesh = AssetLoader<Mesh>::get(data["mesh"].get<std::string>());
    if(data.contains("material")) material = AssetLoader<Material>::get(data["material"].get<std::string>());
}
