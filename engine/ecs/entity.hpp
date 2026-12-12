#pragma once

#include <string>
#include <vector>

#include <glm.hpp>

#include "component.hpp"
#include "transform.hpp"

class World;

// An entity is a node of the scene graph: a name, a parent, a transform relative to that parent and a list of components.
// Entities must be created through World::add_entity and removed through World::mark_for_removal.
class Entity {
    World* world = nullptr;
    friend World; // Only the world can create entities and set their world pointer

    Entity() = default;

public:
    std::string name;
    Entity* parent = nullptr;   // nullptr if this entity is a root of the scene graph
    Transform local_transform;  // Relative to the parent
    std::vector<Component*> components;

    Entity(const Entity&) = delete;
    Entity& operator=(const Entity&) = delete;
    ~Entity();

    World* get_world() const { return world; }

    // Returns the matrix that transforms from this entity's local space to the world space.
    // It is the parent's local-to-world matrix times our own local transform, recursively up to the root.
    glm::mat4 get_local_to_world_matrix() const;

    // Attaches a component that was already created (e.g. by the component factory). The entity becomes its owner.
    Component* add_component(Component* component) {
        component->owner = this;
        components.push_back(component);
        return component;
    }

    // Creates a component of type T, attaches it and returns it.
    template<typename T>
    T* add_component() {
        T* component = new T();
        add_component(component);
        return component;
    }

    // Returns the first component of type T (or of a type derived from T), or nullptr if there is none.
    template<typename T>
    T* get_component() const {
        for(Component* component : components) {
            if(T* casted = dynamic_cast<T*>(component)) return casted;
        }
        return nullptr;
    }

    // Removes and deletes the first component of type T, if any.
    template<typename T>
    void remove_component() {
        for(auto it = components.begin(); it != components.end(); ++it) {
            if(dynamic_cast<T*>(*it)) {
                delete *it;
                components.erase(it);
                return;
            }
        }
    }

    // Reads {"name": ..., "position"/"rotation"/"scale": ..., "components": [{"type": ..., ...}, ...]}.
    // The "children" of the entity are read by the world.
    void deserialize(const json& data);
};
