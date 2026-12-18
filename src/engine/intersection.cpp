#include "intersection.h"
#include "engine/profilers/profile_scope.h"

namespace Intersection {

bool rayAABB(
        const Ray& ray,
        const glm::vec3& bmin,
        const glm::vec3& bmax)
{
    PROFILE_SCOPE("MeshBVH::intersectRayAABB");
    glm::vec3 invD = 1.0f / ray.direction;

    glm::vec3 t0 = (bmin - ray.origin) * invD;
    glm::vec3 t1 = (bmax - ray.origin) * invD;

    glm::vec3 tmin3 = glm::min(t0, t1);
    glm::vec3 tmax3 = glm::max(t0, t1);

    float tmin = glm::max(glm::max(tmin3.x, tmin3.y), tmin3.z);
    float tmax = glm::min(glm::min(tmax3.x, tmax3.y), tmax3.z);

    return (tmax >= glm::max(tmin, 0.0f)) && (tmin <= ray.t);
}

bool raySphere(
        const Ray& ray,
        const glm::vec3& sphereCenter,
        float radius,
        float& intersectionDistance)
{
    glm::vec3 oc = ray.origin - sphereCenter;

    float a = glm::dot(ray.direction, ray.direction);
    float b = 2.0f * glm::dot(oc, ray.direction);
    float c = glm::dot(oc, oc) - radius * radius;

    float discriminant = b * b - 4.0f * a * c;

    if (discriminant < 0.0f) {
        return false;
    }

    float sqrtD = std::sqrt(discriminant);

    float t1 = (-b - sqrtD) / (2.0f * a);
    float t2 = (-b + sqrtD) / (2.0f * a);

    if (t1 >= 0.0f) {
        intersectionDistance = t1;
        return true;
    }

    if (t2 >= 0.0f) {
        intersectionDistance = t2;
        return true;
    }

    return false;
}

bool rayPlane(
        const Ray& ray,
        const glm::vec3& planePoint,
        const glm::vec3& planeNormal,
        glm::vec3& outHit)
{
    const float denom = glm::dot(ray.direction, planeNormal);
    if (std::abs(denom) < 1e-6f)
        return false;

    const float t = glm::dot(planePoint - ray.origin, planeNormal) / denom;
    if (t < 0.f)
        return false;

    outHit = ray.origin + ray.direction * t;
    return true;
}

bool raySegmentDist(
        const Ray& ray,
        const glm::vec3& a,
        const glm::vec3& b,
        float& outDistance,
        float& outRayT)
{
    const glm::vec3 d1 = ray.direction;
    const glm::vec3 d2 = b - a;
    const glm::vec3 r = ray.origin - a;

    const float aa = glm::dot(d1, d1);
    const float bb = glm::dot(d1, d2);
    const float cc = glm::dot(d2, d2);
    const float dd = glm::dot(d1, r);
    const float ee = glm::dot(d2, r);

    if (aa < 1e-12f || cc < 1e-12f)
        return false;

    const float denom = aa * cc - bb * bb;
    float rayT;
    float segT;

    if (denom < 1e-8f) {
        segT = 0.f;
        rayT = -dd / aa;
    } else {
        rayT = (bb * ee - cc * dd) / denom;
        segT = (aa * ee - bb * dd) / denom;
    }

    segT = std::clamp(segT, 0.f, 1.f);
    rayT = (bb * segT - dd) / aa;

    if (rayT < 0.f) {
        rayT = 0.f;
        segT = std::clamp(ee / cc, 0.f, 1.f);
    }

    const glm::vec3 closestRay = ray.origin + d1 * rayT;
    const glm::vec3 closestSeg = a + d2 * segT;
    outDistance = glm::length(closestRay - closestSeg);
    outRayT = rayT;
    return true;
}

std::optional<TriangleHit> rayTriangle(
        const Ray& ray,
        const Triangle& triangle)
{
    // From https://en.wikipedia.org/wiki/M%C3%B6ller%E2%80%93Trumbore_intersection_algorithm
    constexpr float epsilon = std::numeric_limits<float>::epsilon();

    glm::vec3 edge1 = triangle.v1 - triangle.v0;
    glm::vec3 edge2 = triangle.v2 - triangle.v0;

    const glm::vec3 normal = cross(edge1, edge2);
    if (dot(normal, ray.direction) > 0) return {};

    glm::vec3 ray_cross_e2 = cross(ray.direction, edge2);
    float det = dot(edge1, ray_cross_e2);

    if (std::abs(det) < epsilon) return {};

    float inv_det = 1.0 / det;
    glm::vec3 s = ray.origin - triangle.v0;
    float u = inv_det * dot(s, ray_cross_e2);

    if (u < -epsilon || u - 1 > epsilon) return {};

    glm::vec3 s_cross_e1 = cross(s, edge1);
    float v = inv_det * dot(ray.direction, s_cross_e1);

    if (v < -epsilon || u + v - 1 > epsilon) return {};

    float t = inv_det * dot(edge2, s_cross_e1);

    if (t > epsilon)
        return TriangleHit{t, ray.origin + ray.direction * t, normal};
    else
        return {};
}

bool pointRect(
        const glm::vec2& point,
        const glm::vec2& rectPos,
        const glm::vec2& rectSize)
{
    return point.x >= rectPos.x &&
           point.x <= rectPos.x + rectSize.x &&
           point.y >= rectPos.y &&
           point.y <= rectPos.y + rectSize.y;
}

bool aabbAABB(
        const glm::vec3& bmin1,
        const glm::vec3& bmax1,
        const glm::vec3& bmin2,
        const glm::vec3& bmax2)
{
    return (bmin1.x <= bmax2.x && bmax1.x >= bmin2.x) &&
           (bmin1.y <= bmax2.y && bmax1.y >= bmin2.y) &&
           (bmin1.z <= bmax2.z && bmax1.z >= bmin2.z);
}

bool sphereSphere(
        const glm::vec3& center1,
        float radius1,
        const glm::vec3& center2,
        float radius2,
        glm::vec3& outNormal,
        float& outDepth)
{
    const glm::vec3 delta = center1 - center2;
    const float dist2 = glm::dot(delta, delta);
    const float reach = radius1 + radius2;
    if (dist2 > reach * reach)
        return false;

    const float dist = std::sqrt(dist2);
    outNormal = dist > 0.f ? delta / dist : glm::vec3(0.f, 1.f, 0.f);
    outDepth = reach - dist;
    return true;
}

bool sphereCapsule(
        const glm::vec3& sphereCenter,
        float sphereRadius,
        const glm::vec3& capsuleCenter,
        float capsuleRadius,
        float height,
        glm::vec3& outNormal,
        float& outDepth)
{
    const float halfSegment = glm::max(0.f, 0.5f * height - capsuleRadius);
    const glm::vec3 a = capsuleCenter - glm::vec3(0.f, halfSegment, 0.f);
    const glm::vec3 b = capsuleCenter + glm::vec3(0.f, halfSegment, 0.f);

    const glm::vec3 ab = b - a;
    const float abLen2 = glm::dot(ab, ab);
    float t = 0.f;
    if (abLen2 > 0.f)
        t = glm::clamp(glm::dot(sphereCenter - a, ab) / abLen2, 0.f, 1.f);

    const glm::vec3 closest = a + ab * t;
    const glm::vec3 delta = sphereCenter - closest;
    const float dist2 = glm::dot(delta, delta);
    const float reach = sphereRadius + capsuleRadius;
    if (dist2 > reach * reach)
        return false;

    const float dist = std::sqrt(dist2);
    outNormal = dist > 0.f ? delta / dist : glm::vec3(0.f, 1.f, 0.f);
    outDepth = reach - dist;
    return true;
}

}
