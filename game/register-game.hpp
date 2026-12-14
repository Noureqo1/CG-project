#pragma once

// Adds the game's component and system types to the engine's factories, so scene files can use them by name:
//   components: "Collectible", "Progress Slot", "Timer Bar"
//   systems:    "collect-game"
// The engine does not include any game file: the game plugs itself in from main.cpp.
void register_game_types();
