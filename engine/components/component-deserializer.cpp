#include "component-deserializer.hpp"

#include <stdio.h>
#include <unordered_map>

#include "camera.hpp"
#include "mesh-renderer.hpp"
#include "free-camera-controller.hpp"
#include "movement.hpp"
#include "collider.hpp"
#include "character-controller.hpp"

// The component types registered from outside the engine: type name -> function that creates one.
// A function-local static, so it exists before any registration call.
static std::unordered_map<std::string, std::function<Component*()>>& registered_types() {
    static std::unordered_map<std::string, std::function<Component*()>> types;
    return types;
}

void register_component_type(const std::string& name, std::function<Component*()> factory) {
    registered_types()[name] = std::move(factory);
}

Component* create_component(const std::string& type) {
    // The engine's own component types
    if(type == "Camera") return new CameraComponent();
    if(type == "Mesh Renderer") return new MeshRendererComponent();
    if(type == "Free Camera Controller") return new FreeCameraControllerComponent();
    if(type == "Movement") return new MovementComponent();
    if(type == "Collider") return new ColliderComponent();
    if(type == "Character Controller") return new CharacterControllerComponent();
    // Types registered by the game
    auto it = registered_types().find(type);
    if(it != registered_types().end()) return it->second();
    printf("Unknown component type \"%s\"\n", type.c_str());
    return nullptr;
}
