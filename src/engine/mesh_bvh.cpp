#include "engine/mesh_bvh.h"
#include "engine/profilers/profile_scope.h"
#include "engine/raycasting.h"
#include "engine/intersection.h"
#include "engine/engine.h"
#include "asset_manager/model.h"

#include <algorithm>
#include <glm/gtc/matrix_inverse.hpp>

void MeshBVH::build(Model& model) {
    triangles.clear();
    nodes.clear();

    nodesUsed = 1;
    rootNodeIdx = 0;

    for (const auto& sm : model.getParts()) {
        const auto& mesh = sm.mesh;

        for (size_t i = 0; i < mesh.indices.size(); i += 3) {
            uint32_t i0 = mesh.indices[i + 0];
            uint32_t i1 = mesh.indices[i + 1];
            uint32_t i2 = mesh.indices[i + 2];

            const glm::vec3& v0 = mesh.vertices[i0].Position;
            const glm::vec3& v1 = mesh.vertices[i1].Position;
            const glm::vec3& v2 = mesh.vertices[i2].Position;

            Triangle t;
            t.v0 = v0;
            t.v1 = v1;
            t.v2 = v2;
            t.centroid = (v0 + v1 + v2) * 0.3333f;

            triangles.push_back(t);
        }
    }

    nodes.resize(triangles.size() * 2 - 1);

    MeshBVHNode& root = nodes[rootNodeIdx];
    root.leftChild = root.rightChild = 0;
    root.firstPrim = 0;
    root.primCount = triangles.size();

    updateNodeBounds(rootNodeIdx);
    subdivide(rootNodeIdx);
}

void MeshBVH::updateNodeBounds(uint32_t nodeIdx) {
    MeshBVHNode& node = nodes[nodeIdx];

    node.aabbMin = glm::vec3(1e30f);
    node.aabbMax = glm::vec3(-1e30f);

    for (uint32_t i = 0; i < node.primCount; i++) {
        const Triangle& tri = triangles[node.firstPrim + i];

        glm::vec3 triMin = glm::min(tri.v0, glm::min(tri.v1, tri.v2));
        glm::vec3 triMax = glm::max(tri.v0, glm::max(tri.v1, tri.v2));

        node.aabbMin = glm::min(node.aabbMin, triMin);
        node.aabbMax = glm::max(node.aabbMax, triMax);
    }
}

void MeshBVH::subdivide(uint32_t nodeIdx) {
    MeshBVHNode& node = nodes[nodeIdx];

    if (node.primCount <= 8)
        return;

    glm::vec3 extent = node.aabbMax - node.aabbMin;

    int axis = 0;
    if (extent.y > extent.x) axis = 1;
    if (extent.z > extent[axis]) axis = 2;

    std::nth_element(
            triangles.begin() + node.firstPrim,
            triangles.begin() + node.firstPrim + node.primCount / 2,
            triangles.begin() + node.firstPrim + node.primCount,
            [&](const Triangle& a, const Triangle& b)
            {
            return a.centroid[axis] < b.centroid[axis];
            }
            );

    float splitPos =
        triangles[node.firstPrim + node.primCount / 2].centroid[axis];

    uint32_t i = node.firstPrim;
    uint32_t j = node.firstPrim + node.primCount - 1;

    while (i <= j) {
        if (triangles[i].centroid[axis] < splitPos)
            i++;
        else
            std::swap(triangles[i], triangles[j--]);
    }

    uint32_t leftCount = i - node.firstPrim;

    if (leftCount == 0 || leftCount == node.primCount)
        return;

    uint32_t leftChild = nodesUsed++;
    uint32_t rightChild = nodesUsed++;

    nodes[leftChild].firstPrim = node.firstPrim;
    nodes[leftChild].primCount = leftCount;

    nodes[rightChild].firstPrim = i;
    nodes[rightChild].primCount = node.primCount - leftCount;

    node.leftChild = leftChild;
    node.rightChild = rightChild;

    nodes[leftChild].leftChild = nodes[leftChild].rightChild = 0;
    nodes[rightChild].leftChild = nodes[rightChild].rightChild = 0;

    node.primCount = 0;

    updateNodeBounds(leftChild);
    updateNodeBounds(rightChild);

    subdivide(leftChild);
    subdivide(rightChild);
}

void MeshBVH::intersectBVH(Ray& ray, uint32_t nodeIdx, const glm::mat4& world) {
    PROFILE_SCOPE("MeshBVH::intersectBVH");
    _intersectBVH(ray, nodeIdx, world);
}

void MeshBVH::_intersectBVH(Ray& ray, uint32_t nodeIdx, const glm::mat4& world) {
    const MeshBVHNode& node = nodes[nodeIdx];
    if (!Intersection::rayAABB(ray, node.aabbMin, node.aabbMax))
        return;

    // ENGINE().debugRenderer.aabb(
    //     world,
    //     node.aabbMin,
    //     node.aabbMax,
    //     {1,0,0}
    // );
    //
    if (node.primCount > 0) {
        PROFILE_SCOPE("TriangleIntersection");
        for (uint32_t i = 0; i < node.primCount; i++) {
            const Triangle& tri = triangles[node.firstPrim + i];

            auto hit = Intersection::rayTriangle(ray, tri);
  
            if (hit && hit->t < ray.t)
                ray.t = hit->t;
        }
        return;
    }

    _intersectBVH(ray, node.leftChild, world);
    _intersectBVH(ray, node.rightChild, world);
}

bool MeshBVH::intersectCapsule(
        const glm::vec3& segA,
        const glm::vec3& segB,
        float radius,
        const glm::mat4& world,
        glm::vec3& outNormal,
        float& outDepth) const
{
    PROFILE_SCOPE("MeshBVH::intersectCapsule");
    if (nodes.empty())
        return false;

    CapsuleQuery best;
    intersectCapsuleNode(rootNodeIdx, segA, segB, radius, best);
    if (!best.hit)
        return false;

    drawCapsuleHit(world, best);
    outNormal = best.normal;
    outDepth = best.depth;
    return true;
}

bool MeshBVH::intersectSphere(
        const glm::vec3& center,
        float radius,
        const glm::mat4& world,
        glm::vec3& outNormal,
        float& outDepth) const
{
    return intersectCapsule(center, center, radius, world, outNormal, outDepth);
}

void MeshBVH::intersectCapsuleNode(
        uint32_t nodeIdx,
        const glm::vec3& segA,
        const glm::vec3& segB,
        float radius,
        CapsuleQuery& best) const
{
    const MeshBVHNode& node = nodes[nodeIdx];
    if (node.primCount == 0 && node.leftChild == 0 && node.rightChild == 0)
        return;

    const glm::vec3 expandedMin = node.aabbMin - glm::vec3(radius);
    const glm::vec3 expandedMax = node.aabbMax + glm::vec3(radius);
    if (!Intersection::segmentAABB(segA, segB, expandedMin, expandedMax))
        return;

    if (node.primCount > 0) {
        for (uint32_t i = 0; i < node.primCount; ++i) {
            const Triangle& tri = triangles[node.firstPrim + i];
            glm::vec3 normal;
            glm::vec3 point;
            float depth = 0.f;
            if (!Intersection::capsuleTriangle(
                    segA, segB, radius, tri, normal, depth, point))
                continue;
            if (!best.hit || depth > best.depth) {
                best.hit = true;
                best.depth = depth;
                best.normal = normal;
                best.point = point;
                best.triangle = tri;
                best.leafMin = node.aabbMin;
                best.leafMax = node.aabbMax;
            }
        }
        return;
    }

    intersectCapsuleNode(node.leftChild, segA, segB, radius, best);
    intersectCapsuleNode(node.rightChild, segA, segB, radius, best);
}

void MeshBVH::drawCapsuleHit(const glm::mat4& world, const CapsuleQuery& hit) const {
    DebugRenderer& debug = ENGINE().debugRenderer;
    debug.aabb(world, hit.leafMin, hit.leafMax, {1.f, 0.25f, 0.15f});

    const auto toWorld = [&](const glm::vec3& p) {
        return glm::vec3(world * glm::vec4(p, 1.f));
    };
    const glm::vec3 color{1.f, 0.85f, 0.2f};
    debug.line(toWorld(hit.triangle.v0), toWorld(hit.triangle.v1), color, false);
    debug.line(toWorld(hit.triangle.v1), toWorld(hit.triangle.v2), color, false);
    debug.line(toWorld(hit.triangle.v2), toWorld(hit.triangle.v0), color, false);

    glm::vec3 normal = glm::transpose(glm::mat3(glm::inverse(world))) * hit.normal;
    const float normalLen = glm::length(normal);
    if (normalLen > 1e-8f)
        normal /= normalLen;
    else
        normal = glm::vec3(0.f, 1.f, 0.f);
    debug.arrow(toWorld(hit.point), normal, 0.25f, {0.2f, 1.f, 0.35f}, false);
}
