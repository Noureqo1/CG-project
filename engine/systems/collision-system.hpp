#pragma once

#include "system.hpp"

// Keeps moving entities out of solid ones. Every frame, each "dynamic" sphere collider that overlaps a "solid"
// collider is pushed out by the smallest move that separates them (see sphere_vs_box). Because only the
// overlapping part is removed, a character walking diagonally into a wall slides along it instead of stopping.
// Run it after the systems that move entities, so nothing ends a frame inside a wall.
class CollisionSystem : public System {
public:
    void update(World* world, float delta_time) override;
};
