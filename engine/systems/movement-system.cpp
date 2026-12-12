#include "movement-system.hpp"

#include "../ecs/world.hpp"
#include "../components/movement.hpp"

void MovementSystem::update(World* world, float delta_time) {
    for(Entity* entity : world->get_entities()) {
        MovementComponent* movement = entity->get_component<MovementComponent>();
        if(!movement) continue;
        // Velocities are per second, so multiplying by delta time gives the same speed at any frame rate.
        entity->local_transform.position += movement->linear_velocity * delta_time;
        entity->local_transform.rotation += movement->angular_velocity * delta_time;
    }
}
