#include "world.hpp"

#include <algorithm>

Entity* World::add_entity() {
    Entity* entity = new Entity();
    entity->world = this;
    entities.push_back(entity);
    return entity;
}

void World::delete_marked_entities() {
    if(marked_for_removal.empty()) return;

    // A child cannot outlive its parent (its parent pointer would dangle), so we also mark all the descendants.
    // We repeat until no new entity is marked, since a grandchild is only found after its parent is marked.
    bool changed = true;
    while(changed) {
        changed = false;
        for(Entity* entity : entities) {
            if(entity->parent && marked_for_removal.count(entity->parent) && !marked_for_removal.count(entity)) {
                marked_for_removal.insert(entity);
                changed = true;
            }
        }
    }

    // Remove the marked entities from the list, then delete them.
    entities.erase(std::remove_if(entities.begin(), entities.end(), [this](Entity* entity) {
        return marked_for_removal.count(entity) > 0;
    }), entities.end());
    for(Entity* entity : marked_for_removal) delete entity;
    marked_for_removal.clear();
}

void World::clear() {
    for(Entity* entity : entities) delete entity;
    entities.clear();
    marked_for_removal.clear();
}

void World::deserialize(const json& data, Entity* parent) {
    if(!data.is_array()) return;
    for(const json& entity_data : data) {
        Entity* entity = add_entity();
        entity->parent = parent;
        entity->deserialize(entity_data);
        if(entity_data.contains("children")) deserialize(entity_data["children"], entity);
    }
}
