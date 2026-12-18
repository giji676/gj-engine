#pragma once

#include <iostream>
#include <vector>

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "engine/profilers/profile_scope.h"
#include "engine/scene.h"
#include "engine/collision.h"

inline bool isPlayer(const Scene& scene, const Entity& e) {
    if (!scene.tagRegistry.hasName("player") || !scene.has<Tag>(e))
        return false;
    return hasTag(scene.get<Tag>(e), scene.tagRegistry.byName("player"));
}

inline const Model* colliderModel(const Scene& scene, const Entity& e) {
    if (!scene.has<Object>(e))
        return nullptr;
    return scene.get<Object>(e).model;
}

inline void pushTransform(Scene& scene, const Entity& e, const glm::vec3& worldDelta) {
    Transform& transform = scene.get<Transform>(e);

    glm::vec3 localDelta = worldDelta;
    if (scene.has<Hierarchy>(e)) {
        const Entity parent = scene.get<Hierarchy>(e).parent;
        if (scene.isValid(parent) && scene.has<Transform>(parent)) {
            const glm::mat4& parentWorld = scene.get<Transform>(parent).worldMatrix;
            localDelta = glm::vec3(glm::inverse(parentWorld) * glm::vec4(worldDelta, 0.f));
        }
    }

    transform.position += localDelta;
    transform.worldMatrix[3] += glm::vec4(worldDelta, 0.f);
    transform.worldInvMatrix = glm::inverse(transform.worldMatrix);
}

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

                const bool playerA = isPlayer(scene, entityA);
                const bool playerB = isPlayer(scene, entityB);
                if (playerA == playerB)
                    continue;

                const Collider& colB = scene.get<Collider>(entityB);
                const glm::mat4& worldB = scene.get<Transform>(entityB).worldMatrix;

                const CollisionHit hit = Collision::objectObjectCollision(
                    colA, worldA, colliderModel(scene, entityA),
                    colB, worldB, colliderModel(scene, entityB));
                if (!hit.hit || hit.penetration <= 0.f)
                    continue;

                const glm::vec3 push = (playerA ? hit.normal : -hit.normal) * hit.penetration;
                pushTransform(scene, playerA ? entityA : entityB, push);
            }
        }
    }
};
