#pragma once

#include <cfloat>
#include <glm/glm.hpp>

#include "engine/entity.h"

struct triangle3 {
    glm::vec3 a;
    glm::vec3 b;
    glm::vec3 c;
};

struct RaycastHit {
    Entity entity = Entity::invalid();
    float distance = FLT_MAX;
};

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
    float t = FLT_MAX;
};

struct TriangleHit {
    float t;
    glm::vec3 position;
    glm::vec3 normal;
};

struct RaycastPending;

class Raycasting {
public:
    RaycastHit castRay(const Ray& ray);

    void checkIntersect(
        Entity e,
        const Ray& ray,
        RaycastHit& bestHit,
        RaycastPending& pending);
};
