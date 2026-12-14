#include "register-game.hpp"

#include "engine/components/component-deserializer.hpp"
#include "engine/systems/system.hpp"
#include "game/components/collectible.hpp"
#include "game/components/hud.hpp"
#include "game/systems/collect-game-system.hpp"

void register_game_types() {
    register_component_type("Collectible", [] { return (Component*)new CollectibleComponent(); });
    register_component_type("Progress Slot", [] { return (Component*)new ProgressSlotComponent(); });
    register_component_type("Timer Bar", [] { return (Component*)new TimerBarComponent(); });
    register_system_type("collect-game", [] { return (System*)new CollectGameSystem(); });
}
