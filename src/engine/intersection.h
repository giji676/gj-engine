#pragma once

#include <glm/glm.hpp>
#include <optional>

#include "engine/defines.h"
#include "engine/raycasting.h"

namespace Intersection {
    // ----------------------------------------------------
    // Ray
    // ----------------------------------------------------
    bool rayAABB(
        const Ray& ray,
        const glm::vec3& bmin,
        const glm::vec3& bmax);

    bool raySphere(
        const Ray& ray,
        const glm::vec3& sphereCenter,
        float radius,
        float& intersectionDistance);

    bool rayPlane(
        const Ray& ray,
        const glm::vec3& planePoint,
        const glm::vec3& planeNormal,
        glm::vec3& outHit);

    // Closest distance between a ray and a finite segment [a, b].
    // outRayT is the ray parameter of the closest point (must be >= 0).
    bool raySegmentDist(
        const Ray& ray,
        const glm::vec3& a,
        const glm::vec3& b,
        float& outDistance,
        float& outRayT);

    std::optional<TriangleHit> rayTriangle(
        const Ray& ray,
        const Triangle& triangle);

    // ----------------------------------------------------
    // Point
    // ----------------------------------------------------
    bool pointRect(
        const glm::vec2& point,
        const glm::vec2& rectPos,
        const glm::vec2& rectSize);

    // ----------------------------------------------------
    // Collision
    // ----------------------------------------------------
    bool aabbAABB(
        const glm::vec3& bmin1,
        const glm::vec3& bmax1,
        const glm::vec3& bmin2,
        const glm::vec3& bmax2);

    // Segment [a, b], parameterized over t in [0, 1].
    bool segmentAABB(
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& bmin,
        const glm::vec3& bmax);

    // Capsule is the segment [segA, segB] expanded by radius.
    // outNormal points from the triangle toward the segment.
    bool capsuleTriangle(
        const glm::vec3& segA,
        const glm::vec3& segB,
        float radius,
        const Triangle& triangle,
        glm::vec3& outNormal,
        float& outDepth,
        glm::vec3& outPoint);

    // outNormal moves center1 out of center2. outDepth is the overlap.
    bool sphereSphere(
        const glm::vec3& center1,
        float radius1,
        const glm::vec3& center2,
        float radius2,
        glm::vec3& outNormal,
        float& outDepth);

    // Y-aligned capsule. height is the total height, including both caps.
    // outNormal moves the sphere out of the capsule.
    bool sphereCapsule(
        const glm::vec3& sphereCenter,
        float sphereRadius,
        const glm::vec3& capsuleCenter,
        float capsuleRadius,
        float height,
        glm::vec3& outNormal,
        float& outDepth);

    // Capsules are segments expanded by radius.
    // outNormal moves the first segment out of the second.
    bool capsuleCapsule(
        const glm::vec3& a0,
        const glm::vec3& a1,
        float radiusA,
        const glm::vec3& b0,
        const glm::vec3& b1,
        float radiusB,
        glm::vec3& outNormal,
        float& outDepth);
};
