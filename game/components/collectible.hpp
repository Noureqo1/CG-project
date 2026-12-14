#pragma once

#include "engine/ecs/component.hpp"

// Marks an entity as an item the player must collect. It has no data: it is a "tag" that the CollectGameSystem
// looks for. The item also needs a ColliderComponent, which the system tests against the player's collider.
class CollectibleComponent : public Component {
public:
    void deserialize(const json& data) override {}
};
