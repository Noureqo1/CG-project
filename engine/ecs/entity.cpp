#include "entity.hpp"

#include <stdio.h>

#include "../components/component-deserializer.hpp"

Entity::~Entity() {
    for(Component* component : components) delete component;
    components.clear();
}

glm::mat4 Entity::get_local_to_world_matrix() const {
    glm::mat4 local_to_parent = local_transform.to_mat4();
    if(parent) return parent->get_local_to_world_matrix() * local_to_parent;
    return local_to_parent;
}

void Entity::deserialize(const json& data) {
    if(!data.is_object()) return;
    name = data.value("name", name);
    local_transform.deserialize(data);
    if(data.contains("components")) {
        for(const json& component_data : data["components"]) {
            std::string type = component_data.value("type", std::string(""));
            Component* component = create_component(type);
            if(!component) continue;
            add_component(component);
            component->deserialize(component_data);
        }
    }
}
