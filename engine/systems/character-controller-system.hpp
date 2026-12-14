#pragma once

#include "system.hpp"

// Moves every entity that has a CharacterControllerComponent (usually one, the player) on the ground (X-Z plane):
//   - Hold the left mouse button and move the mouse, or use the Left/Right arrows, to turn (yaw only).
//   - W/S walk forward/backward, A/D strafe left/right, Left-Shift sprints.
//   - The position is kept inside the component's bounds.
// It changes the entity's local transform, so the character should be a root entity. Its children (body, camera)
// follow it through the scene graph.
class CharacterControllerSystem : public System {
    Application* app = nullptr;

public:
    void setup(Application* app, const json& config) override { this->app = app; }
    void update(World* world, float delta_time) override;
    void destroy() override;
};
