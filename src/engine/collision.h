#pragma once

#include "engine/scene.h"

class Collision {
public:
    static bool objectObjectCollision(
        const Collider& a, const glm::mat4& worldA,
        const Collider& b, const glm::mat4& worldB);
private:
};
