#include <algorithm>
#include <atomic>
#include <future>
#include <limits>
#include <vector>

#include "raycasting.h"
#include "engine.h"
#include "engine/asset_manager/model.h"
#include "engine/intersection.h"
#include "engine/profilers/profile_scope.h"
#include "glm/geometric.hpp"

struct RayCandidate {
    Entity entity;
    const Object* object;
    const Transform* transform;
    float sphereDist;
};

RaycastHit Raycasting::castRay(const Ray& ray) {
    PROFILE_SCOPE("Raycasting::castRay");
    RaycastHit bestHit;

    Scene& scene = ENGINE().scene;
    if (!scene.isValid(scene.root))
        return bestHit;

    // Broadphase on main thread: extract immutable pointers so workers never touch `scene`
    thread_local std::vector<Entity> stack;
    thread_local std::vector<RayCandidate> candidates;
    stack.clear();
    candidates.clear();
    stack.push_back(scene.root);

    while (!stack.empty()) {
        Entity e = stack.back();
        stack.pop_back();

        if (!scene.isValid(e))
            continue;

        if (scene.has<Object>(e) && scene.has<Transform>(e)) {
            const Object& object = scene.get<Object>(e);
            const Transform& transform = scene.get<Transform>(e);
            if (object.model) {
                const Bounds& bounds = object.model->getBounds();
                if (bounds.size != glm::vec3(0.0f)) {
                    const glm::mat4& worldMat = transform.worldMatrix;
                    glm::vec3 worldScale(
                        glm::length(glm::vec3(worldMat[0])),
                        glm::length(glm::vec3(worldMat[1])),
                        glm::length(glm::vec3(worldMat[2]))
                    );

                    float radius = 0.5f * glm::length(bounds.size * worldScale);
                    glm::vec3 center = glm::vec3(worldMat * glm::vec4(bounds.center, 1.0f));

                    float sphereDist;
                    if (Intersection::raySphere(ray, center, radius, sphereDist)) {
                        candidates.push_back({e, &object, &transform, sphereDist});
                    }
                }
            }
        }

        if (scene.has<Hierarchy>(e)) {
            const auto& children = scene.get<Hierarchy>(e).children;
            stack.insert(stack.end(), children.begin(), children.end());
        }
    }

    if (candidates.empty())
        return bestHit;

    // Sort front-to-back
    std::sort(candidates.begin(), candidates.end(),
        [](const RayCandidate& a, const RayCandidate& b) {
            return a.sphereDist < b.sphereDist;
        });

    // One chunk per hardware thread. Chunk 0 stays on this thread so the
    // pool workers plus main fill the machine instead of oversubscribing it.
    const size_t slots = std::min(
        std::max<size_t>(1, ENGINE().threadPool.size()),
        candidates.size());
    const size_t chunkSize = (candidates.size() + slots - 1) / slots;

    std::atomic<float> sharedBestDist{std::numeric_limits<float>::max()};
    std::vector<RaycastHit> chunkHits(slots);

    const RayCandidate* candData = candidates.data();
    const size_t candCount = candidates.size();

    auto runChunk = [&](size_t c) {
        const size_t start = c * chunkSize;
        const size_t end = std::min(start + chunkSize, candCount);
        RaycastHit localBest;

        for (size_t i = start; i < end; ++i) {
            float currentGlobalBest = sharedBestDist.load(std::memory_order_relaxed);
            if (candData[i].sphereDist >= currentGlobalBest)
                break;

            const Object& object = *candData[i].object;
            const Transform& transform = *candData[i].transform;

            Ray localRay;
            localRay.origin = glm::vec3(
                transform.worldInvMatrix * glm::vec4(ray.origin, 1.0f));
            localRay.direction = glm::normalize(glm::vec3(
                transform.worldInvMatrix * glm::vec4(ray.direction, 0.0f)));
            // Keep default localRay.t initialization (do NOT overwrite with world-space distance)

            object.model->bvh.intersectBVH(
                localRay,
                object.model->bvh.rootNodeIdx,
                transform.worldMatrix);

            if (localRay.t < localBest.distance) {
                localBest.distance = localRay.t;
                localBest.entity = candData[i].entity;

                float prev = sharedBestDist.load(std::memory_order_relaxed);
                while (localRay.t < prev &&
                       !sharedBestDist.compare_exchange_weak(prev, localRay.t, std::memory_order_relaxed)) {}
            }
        }

        chunkHits[c] = localBest;
    };

    // Chunk 0 is the nearest slice, so it does the most traversal. Run it
    // here. The other slots wake pool workers, and future::get blocks if
    // any of them are still running when this chunk finishes.
    std::vector<std::future<void>> jobs;
    jobs.reserve(slots - 1);
    for (size_t c = 1; c < slots; ++c) {
        jobs.emplace_back(ENGINE().threadPool.enqueue([&, c]() {
            runChunk(c);
        }));
    }

    runChunk(0);

    for (auto& job : jobs)
        job.get();

    for (const auto& h : chunkHits) {
        if (h.distance < bestHit.distance) {
            bestHit = h;
        }
    }

    return bestHit;
}
