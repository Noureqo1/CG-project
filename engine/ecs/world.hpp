#pragma once

#include <vector>
#include <unordered_set>

#include "entity.hpp"

// The world is the list of all the entities in the scene. It owns them: it creates and deletes them.
class World {
    std::vector<Entity*> entities;
    std::unordered_set<Entity*> marked_for_removal;

public:
    World() = default;
    World(const World&) = delete;
    World& operator=(const World&) = delete;
    ~World() { clear(); }

    // Creates a new entity in this world (as a root, set its parent to place it in the scene graph).
    Entity* add_entity();

    const std::vector<Entity*>& get_entities() const { return entities; }

    // Entities are not deleted immediately, because a system may still be looping over the entity list.
    // They are deleted at the end of the frame by delete_marked_entities(). The children of a removed entity are removed too.
    void mark_for_removal(Entity* entity) { marked_for_removal.insert(entity); }
    void delete_marked_entities();

    // Deletes every entity.
    void clear();

    // Reads an array of entities from the scene file and adds them under `parent` (nullptr = roots).
    // Each entity may contain a "children" array, which is read recursively with that entity as the parent.
    void deserialize(const json& data, Entity* parent = nullptr);
};
