#pragma once

#include "engine/ecs/component.hpp"

// The in-world HUD. Its entities are children of the camera in the scene file, so they stay at the same place on screen.

// One slot of the progress row: it shows the "on" material once at least index + 1 items are collected,
// and the "off" material before that. The CollectGameSystem swaps the material of the entity's MeshRendererComponent.
class ProgressSlotComponent : public Component {
public:
    int index = 0;

    // Reads {"index": 0}
    void deserialize(const json& data) override {
        if(!data.is_object()) return;
        index = data.value("index", index);
    }
};

// The time bar: the CollectGameSystem sets this entity's scale.x to full_scale_x * (time left / time limit).
// Put the bar's mesh in a child that starts at x = 0 so the bar shrinks toward its left end rather than its middle.
class TimerBarComponent : public Component {
public:
    float full_scale_x = 1.0f;

    // Reads {"fullScaleX": 1}
    void deserialize(const json& data) override {
        if(!data.is_object()) return;
        full_scale_x = data.value("fullScaleX", full_scale_x);
    }
};
