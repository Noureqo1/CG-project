#include "collision-system.hpp"

#include <vector>

#include <gtc/matrix_inverse.hpp>

#include "../ecs/world.hpp"
#include "../components/collider.hpp"
#include "../physics/collision.hpp"

void CollisionSystem::update(World* world, float delta_time) {
    // Split the colliders into the ones that block and the ones that get pushed.
    std::vector<ColliderComponent*> solids, dynamics;
    for(Entity* entity : world->get_entities()) {
        for(Component* component : entity->components) {
            ColliderComponent* collider = dynamic_cast<ColliderComponent*>(component);
            if(!collider) continue;
            if(collider->solid) solids.push_back(collider);
            if(collider->dynamic && collider->shape == ColliderComponent::Shape::Sphere) dynamics.push_back(collider);
        }
    }

    for(ColliderComponent* mover : dynamics) {
        Entity* entity = mover->owner;
        WorldSphere sphere = get_world_sphere(mover);
        glm::vec3 total_push(0.0f);
        for(ColliderComponent* solid : solids) {
            if(solid->owner == entity) continue;
            glm::vec3 push(0.0f);
            bool hit = false;
            if(solid->shape == ColliderComponent::Shape::Box) {
                hit = sphere_vs_box(sphere, get_world_box(solid), &push);
            } else {
                WorldSphere other = get_world_sphere(solid);
                glm::vec3 d = sphere.center - other.center;
                float distance = glm::length(d);
                float overlap = sphere.radius + other.radius - distance;
                if(overlap > 0.0f) {
                    hit = true;
                    push = distance > 1e-6f ? d / distance * overlap : glm::vec3(0.0f, overlap, 0.0f);
                }
            }
            if(!hit) continue;
            // Move the sphere now, so the next solid is tested against the corrected position (e.g. in a corner).
            sphere.center += push;
            total_push += push;
        }
        if(total_push == glm::vec3(0.0f)) continue;

        // The push is in world space, but the entity's position is relative to its parent:
        // bring the push into the parent's space (a direction, so w = 0).
        if(entity->parent) {
            glm::mat4 parent_to_world = entity->parent->get_local_to_world_matrix();
            total_push = glm::vec3(glm::inverse(parent_to_world) * glm::vec4(total_push, 0.0f));
        }
        entity->local_transform.position += total_push;
    }
}
