#pragma once

#include "system.hpp"

// Lets the user fly the camera around (based on the Lab 3 CameraController):
//   - Hold the left mouse button and move the mouse to look around.
//   - W/S: forward/backward, A/D: left/right, Q/E: up/down, Left-Shift: move faster.
// It controls the first entity that has both a CameraComponent and a FreeCameraControllerComponent,
// by changing that entity's local transform (so the camera should be a root entity).
class FreeCameraControllerSystem : public System {
    Application* app = nullptr;

public:
    void setup(Application* app, const json& config) override { this->app = app; }
    void update(World* world, float delta_time) override;
    void destroy() override;
};
