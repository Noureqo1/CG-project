#pragma once

#include "../ecs/component.hpp"

struct Mesh;
struct Material;

// Marks an entity as drawable: the forward renderer draws `mesh` with `material` using the entity's local-to-world matrix.
// Both are shared assets (from the AssetLoaders), so the component does not own them.
class MeshRendererComponent : public Component {
public:
    Mesh* mesh = nullptr;
    Material* material = nullptr;

    // Reads {"mesh": "<mesh asset name>", "material": "<material asset name>"}
    void deserialize(const json& data) override;
};
