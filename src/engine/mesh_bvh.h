#pragma once

#include <glm/glm.hpp>
#include <vector>
#include "raycasting.h"
#include "defines.h"

// https://jacco.ompf2.com/2022/04/13/How-to-build-a-bvh-part-1-basics/

class Model;

struct MeshBVHNode {
    glm::vec3 aabbMin;
    glm::vec3 aabbMax;

    uint32_t leftChild;
    uint32_t rightChild;

    uint32_t firstPrim;
    uint32_t primCount;
};

class MeshBVH {
public:
    std::vector<MeshBVHNode> nodes;

    uint32_t rootNodeIdx = 0;
    uint32_t nodesUsed = 1;

    void build(Model& model);
    void intersectBVH(Ray& ray, uint32_t nodeIdx, const glm::mat4& world);

    // Capsule segment and radius are in model space.
    // outNormal points from the triangle toward the capsule.
    // world is used to draw the hit leaf and contact.
    bool intersectCapsule(
        const glm::vec3& segA,
        const glm::vec3& segB,
        float radius,
        const glm::mat4& world,
        glm::vec3& outNormal,
        float& outDepth) const;

    // Sphere center and radius are in model space.
    bool intersectSphere(
        const glm::vec3& center,
        float radius,
        const glm::mat4& world,
        glm::vec3& outNormal,
        float& outDepth) const;

private:
    struct CapsuleQuery {
        bool hit = false;
        glm::vec3 normal{0.f, 1.f, 0.f};
        float depth = 0.f;
        glm::vec3 point{0.f};
        Triangle triangle{};
        glm::vec3 leafMin{0.f};
        glm::vec3 leafMax{0.f};
    };

    std::vector<Triangle> triangles;

    void updateNodeBounds(uint32_t nodeIdx);
    void subdivide(uint32_t nodeIdx);

    void _intersectBVH(Ray& ray, uint32_t nodeIdx, const glm::mat4& world);
    void intersectCapsuleNode(
        uint32_t nodeIdx,
        const glm::vec3& segA,
        const glm::vec3& segB,
        float radius,
        CapsuleQuery& best) const;
    void drawCapsuleHit(const glm::mat4& world, const CapsuleQuery& hit) const;
};
