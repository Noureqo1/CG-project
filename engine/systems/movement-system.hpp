#pragma once

#include "system.hpp"

// Moves and rotates every entity that has a MovementComponent, using its linear and angular velocities.
class MovementSystem : public System {
public:
    void update(World* world, float delta_time) override;
};
