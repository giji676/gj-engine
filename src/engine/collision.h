#pragma once

#include "engine/scene.h"

class Collision {
public:
    static bool objectObjectCollision(
        const Object& obj1, const glm::mat4& world1,
        const Object& obj2, const glm::mat4& world2);
private:
};
