#include "collision.h"
#include "engine/intersection.h"

bool Collision::objectObjectCollision(
        const Object& obj1, const glm::mat4& world1,
        const Object& obj2, const glm::mat4& world2) {
    glm::vec3 min1, max1, min2, max2;
    transformAABB(obj1.model->getBounds(), world1, min1, max1);
    transformAABB(obj2.model->getBounds(), world2, min2, max2);
    return Intersection::aabbAABB(min1, max1, min2, max2);
}
