#pragma once

#include <cstring>
#include <glad/glad.h>

#include "gj_model/gj_model.h"
#include "material.h"
#include "mesh.h"
#include "engine/mesh_bvh.h"
#include "asset_manager.h"

struct Bounds {
    glm::vec3 min;
    glm::vec3 max;
    glm::vec3 center;
    glm::vec3 size;
};

typedef struct {
    Mesh mesh;
    Material *material;
} SubMesh;

class Model {
public:
    Model(const char *path, AssetManager *assetManager) {
        this->assetManager = assetManager;
        loadModel(path);
        computeBounds();
        bvh.build(*this);
    }
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    MeshBVH bvh;
    const std::vector<SubMesh>& getParts() const;

    const Bounds& getBounds() const;
    void computeBounds();
    uint32_t getTriCount() const { return this->triCount; }

private:
    std::vector<SubMesh> parts;
    std::string directory;
    AssetManager *assetManager;
    Bounds bounds_;
    uint32_t triCount;

    void loadModel(std::string path);
    void processScene(struct gjScene *scene, struct gjModel *model);
    void processNode(struct gjNode *node, struct gjModel *model);
    SubMesh processMesh(struct gjMesh *mesh, struct gjModel *model);
};
