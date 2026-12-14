#pragma once

#include <functional>
#include <string>

#include "../deserialize-utils.hpp"

class Application;
class World;

// A system holds logic: every frame it loops over the entities of the world and acts on those that have
// the components it cares about (e.g. the movement system moves entities with a MovementComponent).
class System {
public:
    virtual ~System() = default;

    // Called once after the scene is loaded, with the system's JSON object from the scene file.
    virtual void setup(Application* app, const json& config) {}

    // Called every frame.
    virtual void update(World* world, float delta_time) = 0;

    // Called once before the application closes, to free the system's resources.
    virtual void destroy() {}
};

// Creates a system from its type name in the scene file's "systems" list:
//   "free-camera-controller", "movement", "character-controller", "collision",
//   or any type added with register_system_type.
// Returns nullptr (and prints an error) if the type is unknown.
System* create_system(const std::string& type);

// Lets code outside the engine (e.g. a game) add its own system types without editing the engine.
// Once registered, create_system(name) calls `factory` to create the system.
void register_system_type(const std::string& name, std::function<System*()> factory);
