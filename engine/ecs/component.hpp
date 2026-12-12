#pragma once

#include "../deserialize-utils.hpp"

class Entity;

// A component is a piece of data attached to an entity (e.g. "this entity is drawn with this mesh",
// "this entity is a camera"). Components hold data; systems hold the logic that reads and updates them.
// This is the abstract base class that every component type inherits from.
class Component {
public:
    Entity* owner = nullptr; // The entity this component is attached to

    virtual ~Component() = default;

    // Reads the component's data from its JSON object in the scene file.
    virtual void deserialize(const json& data) = 0;
};
