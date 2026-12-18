#pragma once

#include "engine/scene.h"

struct CollisionHit {
    bool hit = false;
    // Direction to move A so it separates from B.
    glm::vec3 normal{0.f, 1.f, 0.f};
    float penetration = 0.f;
};

class Collision {
public:
    static CollisionHit objectObjectCollision(
        const Collider& a, const glm::mat4& worldA, const Model* modelA,
        const Collider& b, const glm::mat4& worldB, const Model* modelB);
private:
};
