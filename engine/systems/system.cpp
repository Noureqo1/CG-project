#include "system.hpp"

#include <stdio.h>
#include <unordered_map>

#include "movement-system.hpp"
#include "free-camera-controller-system.hpp"
#include "character-controller-system.hpp"
#include "collision-system.hpp"

// The system types registered from outside the engine: type name -> function that creates one.
static std::unordered_map<std::string, std::function<System*()>>& registered_types() {
    static std::unordered_map<std::string, std::function<System*()>> types;
    return types;
}

void register_system_type(const std::string& name, std::function<System*()> factory) {
    registered_types()[name] = std::move(factory);
}

System* create_system(const std::string& type) {
    // The engine's own system types
    if(type == "movement") return new MovementSystem();
    if(type == "free-camera-controller") return new FreeCameraControllerSystem();
    if(type == "character-controller") return new CharacterControllerSystem();
    if(type == "collision") return new CollisionSystem();
    // Types registered by the game
    auto it = registered_types().find(type);
    if(it != registered_types().end()) return it->second();
    printf("Unknown system type \"%s\"\n", type.c_str());
    return nullptr;
}
