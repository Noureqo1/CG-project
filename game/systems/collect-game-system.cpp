#include "collect-game-system.hpp"

#include <stdio.h>
#include <math.h>

#include "engine/application.hpp"
#include "engine/asset-loader.hpp"
#include "engine/ecs/world.hpp"
#include "engine/components/collider.hpp"
#include "engine/components/character-controller.hpp"
#include "engine/components/mesh-renderer.hpp"
#include "engine/physics/collision.hpp"
#include "game/components/collectible.hpp"
#include "game/components/hud.hpp"

void CollectGameSystem::setup(Application* app, const json& config) {
    this->app = app;
    player_name = config.value("player", player_name);
    title = config.value("title", title);
    time_limit = config.value("timeLimit", time_limit);
    if(time_limit <= 0.0f) time_limit = 1.0f;
    // The assets are loaded before the systems, so the materials can be looked up once here.
    if(config.contains("slotOnMaterial")) slot_on = AssetLoader<Material>::get(config["slotOnMaterial"].get<std::string>());
    if(config.contains("slotOffMaterial")) slot_off = AssetLoader<Material>::get(config["slotOffMaterial"].get<std::string>());
}

Entity* CollectGameSystem::find_player(World* world) const {
    for(Entity* entity : world->get_entities()) {
        if(entity->name == player_name) return entity;
    }
    return nullptr;
}

void CollectGameSystem::update(World* world, float delta_time) {
    // R restarts at any time. The reload happens at the end of the frame (see Application::request_reload).
    if(app->get_input().is_key_just_pressed(GLFW_KEY_R)) {
        printf("Restarting...\n");
        app->request_reload();
        return;
    }

    Entity* player = find_player(world);
    ColliderComponent* player_collider = player ? player->get_component<ColliderComponent>() : nullptr;

    // First frame: the goal is the number of items in the scene file.
    if(!started) {
        started = true;
        time_left = time_limit;
        for(Entity* entity : world->get_entities()) {
            if(entity->get_component<CollectibleComponent>()) total++;
        }
        printf("%s: collect all %d items in %.0f seconds! (WASD: walk, hold left mouse or arrows: turn, Shift: sprint, R: restart)\n",
               title.c_str(), total, time_limit);
        if(!player_collider) printf("collect-game: no entity named \"%s\" with a Collider, so nothing can be collected\n", player_name.c_str());
    }

    if(state == State::Playing) {
        time_left -= delta_time;

        if(player_collider) {
            WorldSphere player_sphere = get_world_sphere(player_collider);
            for(Entity* entity : world->get_entities()) {
                if(!entity->get_component<CollectibleComponent>()) continue;
                ColliderComponent* item_collider = entity->get_component<ColliderComponent>();
                if(!item_collider || !sphere_vs_sphere(player_sphere, get_world_sphere(item_collider))) continue;
                // The item is deleted at the end of the frame (with its children). Removing its tag now
                // makes sure it cannot be counted twice in this frame.
                entity->remove_component<CollectibleComponent>();
                world->mark_for_removal(entity);
                collected++;
                printf("Collected %d/%d (%.0f s left)\n", collected, total, ceilf(time_left));
            }
        }

        if(total > 0 && collected >= total) end_game(player, State::Won);
        else if(time_left <= 0.0f) {
            time_left = 0.0f;
            end_game(player, State::Lost);
        }
    }

    update_hud(world);
    update_title();
}

void CollectGameSystem::end_game(Entity* player, State result) {
    state = result;
    // Stop the player: the controller system skips disabled controllers.
    if(player) {
        if(CharacterControllerComponent* controller = player->get_component<CharacterControllerComponent>()) controller->enabled = false;
    }
    if(result == State::Won) printf("YOU WIN! All %d items collected with %.0f s to spare. Press R to play again.\n", total, ceilf(time_left));
    else printf("TIME'S UP! You collected %d/%d items. Press R to try again.\n", collected, total);
}

void CollectGameSystem::update_hud(World* world) {
    for(Entity* entity : world->get_entities()) {
        if(ProgressSlotComponent* slot = entity->get_component<ProgressSlotComponent>()) {
            MeshRendererComponent* renderer = entity->get_component<MeshRendererComponent>();
            Material* material = slot->index < collected ? slot_on : slot_off;
            if(renderer && material) renderer->material = material;
        }
        if(TimerBarComponent* bar = entity->get_component<TimerBarComponent>()) {
            entity->local_transform.scale.x = bar->full_scale_x * glm::clamp(time_left / time_limit, 0.0f, 1.0f);
        }
    }
}

void CollectGameSystem::update_title() {
    int seconds = (int)ceilf(time_left);
    char text[256];
    if(state == State::Won) snprintf(text, sizeof(text), "%s | YOU WIN! %d/%d items, %d s left | R: play again", title.c_str(), collected, total, seconds);
    else if(state == State::Lost) snprintf(text, sizeof(text), "%s | TIME'S UP! %d/%d items | R: try again", title.c_str(), collected, total);
    else snprintf(text, sizeof(text), "%s | Items %d/%d | Time %d:%02d", title.c_str(), collected, total, seconds / 60, seconds % 60);
    // Changing the title is a call to the OS, so only do it when the text changes (about once per second).
    if(shown_title != text) {
        shown_title = text;
        glfwSetWindowTitle(app->get_window(), text);
    }
}
