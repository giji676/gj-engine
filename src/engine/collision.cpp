#include "collision.h"
#include "engine/intersection.h"

#include <glm/gtc/matrix_inverse.hpp>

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

void worldCapsuleSegment(
        const Collider& capsule,
        const glm::mat4& world,
        glm::vec3& outA,
        glm::vec3& outB,
        float& outRadius) {
    glm::vec3 center;
    float height = 0.f;
    worldCapsule(capsule, world, center, outRadius, height);
    const float half = glm::max(0.f, height * 0.5f - outRadius);
    outA = center - glm::vec3(0.f, half, 0.f);
    outB = center + glm::vec3(0.f, half, 0.f);
}

float meshScale(const glm::mat4& world) {
    return glm::max(
        glm::length(glm::vec3(world[0])),
        glm::max(
            glm::length(glm::vec3(world[1])),
            glm::length(glm::vec3(world[2]))));
}

CollisionHit meshContact(
        bool primitiveIsA,
        const glm::mat4& invMesh,
        float scale,
        const glm::vec3& localNormal,
        float localDepth) {
    CollisionHit hit;
    glm::vec3 worldNormal = glm::transpose(glm::mat3(invMesh)) * localNormal;
    const float normalLen = glm::length(worldNormal);
    if (normalLen > 1e-8f)
        worldNormal /= normalLen;
    else
        worldNormal = glm::vec3(0.f, 1.f, 0.f);

    hit.hit = true;
    hit.normal = primitiveIsA ? worldNormal : -worldNormal;
    hit.penetration = localDepth * scale;
    return hit;
}

}

CollisionHit Collision::objectObjectCollision(
        const Collider& a, const glm::mat4& worldA, const Model* modelA,
        const Collider& b, const glm::mat4& worldB, const Model* modelB) {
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

    if (a.colliderShape == ColliderShape::CAPSULE &&
            b.colliderShape == ColliderShape::CAPSULE) {
        glm::vec3 a0;
        glm::vec3 a1;
        glm::vec3 b0;
        glm::vec3 b1;
        float radiusA = 0.f;
        float radiusB = 0.f;
        worldCapsuleSegment(a, worldA, a0, a1, radiusA);
        worldCapsuleSegment(b, worldB, b0, b1, radiusB);

        glm::vec3 normal;
        float depth = 0.f;
        if (!Intersection::capsuleCapsule(a0, a1, radiusA, b0, b1, radiusB, normal, depth))
            return hit;

        hit.hit = true;
        hit.normal = normal;
        hit.penetration = depth;
        return hit;
    }

    if ((a.colliderShape == ColliderShape::CAPSULE &&
         b.colliderShape == ColliderShape::MESH) ||
        (b.colliderShape == ColliderShape::CAPSULE &&
         a.colliderShape == ColliderShape::MESH)) {
        const bool aIsCapsule = a.colliderShape == ColliderShape::CAPSULE;
        const Collider& capsule = aIsCapsule ? a : b;
        const glm::mat4& capsuleWorld = aIsCapsule ? worldA : worldB;
        const glm::mat4& meshWorld = aIsCapsule ? worldB : worldA;
        const Model* model = aIsCapsule ? modelB : modelA;
        if (!model)
            return hit;

        glm::vec3 segA;
        glm::vec3 segB;
        float radius = 0.f;
        worldCapsuleSegment(capsule, capsuleWorld, segA, segB, radius);

        const glm::mat4 invMesh = glm::inverse(meshWorld);
        const glm::vec3 localA = glm::vec3(invMesh * glm::vec4(segA, 1.f));
        const glm::vec3 localB = glm::vec3(invMesh * glm::vec4(segB, 1.f));
        const float scale = meshScale(meshWorld);
        if (scale <= 1e-8f)
            return hit;

        glm::vec3 localNormal;
        float localDepth = 0.f;
        if (!model->bvh.intersectCapsule(
                localA, localB, radius / scale, meshWorld, localNormal, localDepth))
            return hit;

        return meshContact(aIsCapsule, invMesh, scale, localNormal, localDepth);
    }

    if ((a.colliderShape == ColliderShape::SPHERE &&
         b.colliderShape == ColliderShape::MESH) ||
        (b.colliderShape == ColliderShape::SPHERE &&
         a.colliderShape == ColliderShape::MESH)) {
        const bool aIsSphere = a.colliderShape == ColliderShape::SPHERE;
        const Collider& sphere = aIsSphere ? a : b;
        const glm::mat4& sphereWorld = aIsSphere ? worldA : worldB;
        const glm::mat4& meshWorld = aIsSphere ? worldB : worldA;
        const Model* model = aIsSphere ? modelB : modelA;
        if (!model)
            return hit;

        const glm::vec3 center = glm::vec3(sphereWorld * glm::vec4(sphere.center, 1.f));
        const float radius = worldSphereRadius(sphere.sphereRadius, sphereWorld);
        const glm::mat4 invMesh = glm::inverse(meshWorld);
        const glm::vec3 localCenter = glm::vec3(invMesh * glm::vec4(center, 1.f));
        const float scale = meshScale(meshWorld);
        if (scale <= 1e-8f)
            return hit;

        glm::vec3 localNormal;
        float localDepth = 0.f;
        if (!model->bvh.intersectSphere(
                localCenter, radius / scale, meshWorld, localNormal, localDepth))
            return hit;

        return meshContact(aIsSphere, invMesh, scale, localNormal, localDepth);
    }

    return hit;
}
