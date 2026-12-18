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

void worldCapsule(
        const Collider& capsule,
        const glm::mat4& world,
        glm::vec3& outCenter,
        float& outRadius,
        float& outHeight) {
    outCenter = glm::vec3(world * glm::vec4(capsule.center, 1.f));

    const float radialScale = glm::max(
        glm::length(glm::vec3(world[0])),
        glm::length(glm::vec3(world[2])));
    const float axialScale = glm::length(glm::vec3(world[1]));

    outRadius = capsule.capsuleRadius * radialScale;
    const float innerHalf = glm::max(
        0.f, capsule.capsuleHeight * 0.5f - capsule.capsuleRadius) * axialScale;
    outHeight = innerHalf * 2.f + outRadius * 2.f;
}

}

CollisionHit Collision::objectObjectCollision(
        const Collider& a, const glm::mat4& worldA,
        const Collider& b, const glm::mat4& worldB) {
    CollisionHit hit;

    if (a.colliderShape == ColliderShape::SPHERE &&
            b.colliderShape == ColliderShape::SPHERE) {
        glm::vec3 normal;
        float depth = 0.f;
        if (!Intersection::sphereSphere(
                glm::vec3(worldA * glm::vec4(a.center, 1.f)),
                worldSphereRadius(a.sphereRadius, worldA),
                glm::vec3(worldB * glm::vec4(b.center, 1.f)),
                worldSphereRadius(b.sphereRadius, worldB),
                normal,
                depth))
            return hit;

        hit.hit = true;
        hit.normal = normal;
        hit.penetration = depth;
        return hit;
    }

    if ((a.colliderShape == ColliderShape::SPHERE &&
         b.colliderShape == ColliderShape::CAPSULE) ||
        (b.colliderShape == ColliderShape::SPHERE &&
         a.colliderShape == ColliderShape::CAPSULE)) {
        const bool aIsSphere = a.colliderShape == ColliderShape::SPHERE;
        const Collider& sphere = aIsSphere ? a : b;
        const Collider& capsule = aIsSphere ? b : a;
        const glm::mat4& sphereWorld = aIsSphere ? worldA : worldB;
        const glm::mat4& capsuleWorld = aIsSphere ? worldB : worldA;

        glm::vec3 capsuleCenter;
        float capsuleRadius = 0.f;
        float capsuleHeight = 0.f;
        worldCapsule(capsule, capsuleWorld, capsuleCenter, capsuleRadius, capsuleHeight);

        glm::vec3 normal;
        float depth = 0.f;
        if (!Intersection::sphereCapsule(
                glm::vec3(sphereWorld * glm::vec4(sphere.center, 1.f)),
                worldSphereRadius(sphere.sphereRadius, sphereWorld),
                capsuleCenter,
                capsuleRadius,
                capsuleHeight,
                normal,
                depth))
            return hit;

        hit.hit = true;
        hit.normal = aIsSphere ? normal : -normal;
        hit.penetration = depth;
        return hit;
    }

    return hit;
}
