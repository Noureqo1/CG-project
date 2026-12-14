#pragma once

#include <string>

#include "engine/systems/system.hpp"

struct Material;
class Entity;

// The rules of "Shape Hunt": collect every item before the time runs out.
//   - The items are the entities with a CollectibleComponent (counted at the first frame).
//   - When the player's collider overlaps an item's collider, the item is removed and counts as collected.
//   - Win: every item collected. Lose: the time reaches 0. Then the player's controls are turned off.
//   - R restarts the game (the scene is reloaded from the file).
// Progress is shown by the in-world HUD (ProgressSlotComponent, TimerBarComponent), the window title and the console.
// Configured in the scene file:
//   {"type": "collect-game", "player": "player", "timeLimit": 90, "title": "Shape Hunt",
//    "slotOnMaterial": "hud-on", "slotOffMaterial": "hud-off"}
class CollectGameSystem : public System {
    enum class State { Playing, Won, Lost };

    Application* app = nullptr;
    std::string player_name = "player";
    std::string title = "Shape Hunt";
    float time_limit = 90.0f;
    Material* slot_on = nullptr;
    Material* slot_off = nullptr;

    bool started = false;
    State state = State::Playing;
    int total = 0, collected = 0;
    float time_left = 0.0f;
    std::string shown_title; // The last title given to the window, so it is only changed when the text changes

    Entity* find_player(World* world) const;
    void end_game(Entity* player, State result);
    void update_hud(World* world);
    void update_title();

public:
    void setup(Application* app, const json& config) override;
    void update(World* world, float delta_time) override;
};
