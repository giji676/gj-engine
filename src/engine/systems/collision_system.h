#pragma once

#include <iostream>
#include <vector>

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "engine/profilers/profile_scope.h"
#include "engine/scene.h"
#include "engine/collision.h"

struct CollisionSystem {
    void update(Scene& scene) {
        PROFILE_SCOPE("CollisionSystem::update");
        const auto& entities = scene.entitiesWith<Collider>();

        for (size_t i = 0; i < entities.size(); ++i) {
            uint32_t idxA = entities[i];
            Entity entityA{idxA, scene.slots[idxA].gen};
            if (!scene.slots[idxA].alive) continue;

            if (!scene.has<Transform>(entityA)) continue;
            const Collider& colA = scene.get<Collider>(entityA);
            const glm::mat4& worldA = scene.get<Transform>(entityA).worldMatrix;

            for (size_t j = i + 1; j < entities.size(); ++j) {
                uint32_t idxB = entities[j];
                Entity entityB{idxB, scene.slots[idxB].gen};
                if (!scene.slots[idxB].alive) continue;
                if (!scene.has<Transform>(entityB)) continue;

                const Collider& colB = scene.get<Collider>(entityB);
                const glm::mat4& worldB = scene.get<Transform>(entityB).worldMatrix;

                if (!Collision::objectObjectCollision(colA, worldA, colB, worldB))
                    continue;
                if (!scene.has<Object>(entityA) || !scene.has<Object>(entityB))
                    continue;

                // const Object& objA = scene.get<Object>(entityA);
                // const Object& objB = scene.get<Object>(entityB);
                // std::cout << "Collision detected between " << objA.name
                //     << " and " << objB.name << std::endl;
            }
        }
    }
};
