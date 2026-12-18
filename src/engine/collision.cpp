#include "collision.h"
#include "engine/intersection.h"

namespace {

float worldSphereRadius(float radius, const glm::mat4& world) {
    const glm::vec3 scale(
        glm::length(glm::vec3(world[0])),
        glm::length(glm::vec3(world[1])),
        glm::length(glm::vec3(world[2])));
    return radius * glm::max(scale.x, glm::max(scale.y, scale.z));
}

}

bool Collision::objectObjectCollision(
        const Collider& a, const glm::mat4& worldA,
        const Collider& b, const glm::mat4& worldB) {
    if (a.colliderShape != ColliderShape::SPHERE ||
        b.colliderShape != ColliderShape::SPHERE)
        return false;

    return Intersection::sphereSphere(
        glm::vec3(worldA * glm::vec4(a.center, 1.f)),
        worldSphereRadius(a.sphereRadius, worldA),
        glm::vec3(worldB * glm::vec4(b.center, 1.f)),
        worldSphereRadius(b.sphereRadius, worldB));
}
