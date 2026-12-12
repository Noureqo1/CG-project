#pragma once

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
//   "free-camera-controller", "movement"
// Returns nullptr (and prints an error) if the type is unknown. To add a new system type, add it here.
System* create_system(const std::string& type);
