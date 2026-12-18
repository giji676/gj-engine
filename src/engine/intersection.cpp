#include "intersection.h"
#include "engine/profilers/profile_scope.h"

#include <cmath>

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

bool segmentAABB(
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& bmin,
        const glm::vec3& bmax)
{
    const glm::vec3 dir = b - a;
    float tmin = 0.f;
    float tmax = 1.f;

    for (int axis = 0; axis < 3; ++axis) {
        if (std::fabs(dir[axis]) < 1e-8f) {
            if (a[axis] < bmin[axis] || a[axis] > bmax[axis])
                return false;
            continue;
        }

        const float inv = 1.f / dir[axis];
        float t1 = (bmin[axis] - a[axis]) * inv;
        float t2 = (bmax[axis] - a[axis]) * inv;
        if (t1 > t2) {
            const float swap = t1;
            t1 = t2;
            t2 = swap;
        }
        tmin = glm::max(tmin, t1);
        tmax = glm::min(tmax, t2);
        if (tmin > tmax)
            return false;
    }
    return true;
}

namespace {

bool pointInTriangle(
        const glm::vec3& p,
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c)
{
    const glm::vec3 v0 = b - a;
    const glm::vec3 v1 = c - a;
    const glm::vec3 v2 = p - a;
    const float d00 = glm::dot(v0, v0);
    const float d01 = glm::dot(v0, v1);
    const float d11 = glm::dot(v1, v1);
    const float d20 = glm::dot(v2, v0);
    const float d21 = glm::dot(v2, v1);
    const float denom = d00 * d11 - d01 * d01;
    if (std::fabs(denom) < 1e-12f)
        return false;

    const float v = (d11 * d20 - d01 * d21) / denom;
    const float w = (d00 * d21 - d01 * d20) / denom;
    const float u = 1.f - v - w;
    return u >= -1e-4f && v >= -1e-4f && w >= -1e-4f;
}

void closestPointSegmentSegment(
        const glm::vec3& p1, const glm::vec3& q1,
        const glm::vec3& p2, const glm::vec3& q2,
        glm::vec3& c1, glm::vec3& c2)
{
    const glm::vec3 d1 = q1 - p1;
    const glm::vec3 d2 = q2 - p2;
    const glm::vec3 r = p1 - p2;
    const float a = glm::dot(d1, d1);
    const float e = glm::dot(d2, d2);
    const float f = glm::dot(d2, r);
    const float eps = 1e-8f;

    float s = 0.f;
    float t = 0.f;
    if (a <= eps && e <= eps) {
        c1 = p1;
        c2 = p2;
        return;
    }
    if (a <= eps) {
        t = glm::clamp(f / e, 0.f, 1.f);
    } else {
        const float c = glm::dot(d1, r);
        if (e <= eps) {
            s = glm::clamp(-c / a, 0.f, 1.f);
        } else {
            const float b = glm::dot(d1, d2);
            const float denom = a * e - b * b;
            s = denom > eps ? glm::clamp((b * f - c * e) / denom, 0.f, 1.f) : 0.f;
            t = (b * s + f) / e;
            if (t < 0.f) {
                t = 0.f;
                s = glm::clamp(-c / a, 0.f, 1.f);
            } else if (t > 1.f) {
                t = 1.f;
                s = glm::clamp((b - c) / a, 0.f, 1.f);
            }
        }
    }

    c1 = p1 + d1 * s;
    c2 = p2 + d2 * t;
}

}

bool capsuleTriangle(
        const glm::vec3& segA,
        const glm::vec3& segB,
        float radius,
        const Triangle& triangle,
        glm::vec3& outNormal,
        float& outDepth,
        glm::vec3& outPoint)
{
    const glm::vec3 ab = triangle.v1 - triangle.v0;
    const glm::vec3 ac = triangle.v2 - triangle.v0;
    glm::vec3 normal = glm::cross(ab, ac);
    const float normalLen = glm::length(normal);
    if (normalLen < 1e-8f)
        return false;
    normal /= normalLen;

    const float da = glm::dot(segA - triangle.v0, normal);
    const float db = glm::dot(segB - triangle.v0, normal);

    float bestDist2 = 1e30f;
    glm::vec3 bestSeg{0.f};
    glm::vec3 bestTri{0.f};
    bool face = false;

    auto consider = [&](const glm::vec3& onSeg, const glm::vec3& onTri, bool onFace) {
        const float dist2 = glm::dot(onSeg - onTri, onSeg - onTri);
        if (dist2 < bestDist2) {
            bestDist2 = dist2;
            bestSeg = onSeg;
            bestTri = onTri;
            face = onFace;
        }
    };

    if (da * db > 0.f) {
        const bool aCloser = std::fabs(da) <= std::fabs(db);
        const glm::vec3 end = aCloser ? segA : segB;
        const float endDist = aCloser ? da : db;
        const glm::vec3 projected = end - normal * endDist;
        if (pointInTriangle(projected, triangle.v0, triangle.v1, triangle.v2))
            consider(end, projected, true);
    } else {
        const float denom = da - db;
        const float t = std::fabs(denom) > 1e-8f
            ? glm::clamp(da / denom, 0.f, 1.f)
            : 0.f;
        const glm::vec3 point = glm::mix(segA, segB, t);
        const float signedDist = glm::dot(point - triangle.v0, normal);
        const glm::vec3 projected = point - normal * signedDist;
        if (pointInTriangle(projected, triangle.v0, triangle.v1, triangle.v2))
            consider(point, projected, true);
    }

    if (!face) {
        const glm::vec3 verts[3] = {triangle.v0, triangle.v1, triangle.v2};
        for (int i = 0; i < 3; ++i) {
            glm::vec3 onSeg;
            glm::vec3 onEdge;
            closestPointSegmentSegment(
                segA, segB, verts[i], verts[(i + 1) % 3], onSeg, onEdge);
            consider(onSeg, onEdge, false);
        }
    }

    if (bestDist2 >= radius * radius && bestDist2 > 1e-12f)
        return false;

    outPoint = bestTri;
    const float dist = std::sqrt(glm::max(bestDist2, 0.f));
    if (dist > 1e-5f && !face) {
        outNormal = (bestSeg - bestTri) / dist;
        outDepth = radius - dist;
        return outDepth > 0.f;
    }

    if (dist > 1e-5f)
        outNormal = (bestSeg - bestTri) / dist;
    else {
        const float side = glm::dot(segA - bestTri, normal) + glm::dot(segB - bestTri, normal);
        outNormal = side >= 0.f ? normal : -normal;
    }

    const float sa = glm::dot(segA - bestTri, outNormal);
    const float sb = glm::dot(segB - bestTri, outNormal);
    outDepth = radius - glm::min(sa, sb);
    return outDepth > 0.f;
}

bool capsuleCapsule(
        const glm::vec3& a0,
        const glm::vec3& a1,
        float radiusA,
        const glm::vec3& b0,
        const glm::vec3& b1,
        float radiusB,
        glm::vec3& outNormal,
        float& outDepth)
{
    const float reach = radiusA + radiusB;
    const float aBot = glm::min(a0.y, a1.y);
    const float aTop = glm::max(a0.y, a1.y);
    const float bBot = glm::min(b0.y, b1.y);
    const float bTop = glm::max(b0.y, b1.y);
    const float aMid = 0.5f * (aBot + aTop);
    const float bMid = 0.5f * (bBot + bTop);
    const float horiz = glm::length(glm::vec2(a0.x - b0.x, a0.z - b0.z));
    const bool upright =
        std::fabs(a1.x - a0.x) < 1e-4f && std::fabs(a1.z - a0.z) < 1e-4f &&
        std::fabs(b1.x - b0.x) < 1e-4f && std::fabs(b1.z - b0.z) < 1e-4f;

    // Upright capsules. yGap is the separation of the center segments along Y.
    // Positive means one is fully above the other. Negative means the shafts overlap.
    if (upright) {
        const bool aAbove = aMid >= bMid;
        const float ySign = aAbove ? 1.f : -1.f;
        const float yGap = aAbove ? (aBot - bTop) : (bBot - aTop);
        const bool onTop = aAbove ? (aMid >= bTop) : (bMid >= aTop);

        if (yGap > 0.f || onTop) {
            if (yGap > 0.f) {
                const float dist = std::sqrt(horiz * horiz + yGap * yGap);
                if (dist > reach)
                    return false;
                if (horiz <= 1e-5f)
                    outNormal = glm::vec3(0.f, ySign, 0.f);
                else {
                    const glm::vec3 delta(a0.x - b0.x, ySign * yGap, a0.z - b0.z);
                    outNormal = delta / dist;
                }
                outDepth = reach - dist;
                return outDepth > 0.f;
            }

            if (horiz >= reach)
                return false;
            const float needed = horiz <= 1e-5f
                ? reach
                : std::sqrt(glm::max(0.f, reach * reach - horiz * horiz));
            outNormal = glm::vec3(0.f, ySign, 0.f);
            outDepth = needed - yGap;
            return outDepth > 0.f;
        }
    }

    glm::vec3 closestA;
    glm::vec3 closestB;
    closestPointSegmentSegment(a0, a1, b0, b1, closestA, closestB);

    const glm::vec3 delta = closestA - closestB;
    const float dist2 = glm::dot(delta, delta);
    if (dist2 > reach * reach)
        return false;

    const float dist = std::sqrt(dist2);
    if (dist > 0.f) {
        outNormal = delta / dist;
    } else {
        const glm::vec3 mid = (a0 + a1) - (b0 + b1);
        const float midLen = glm::length(mid);
        outNormal = midLen > 1e-6f ? mid / midLen : glm::vec3(0.f, 1.f, 0.f);
    }
    outDepth = reach - dist;
    return true;
}

}
