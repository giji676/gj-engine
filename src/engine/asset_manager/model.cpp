#include <cfloat>

#include "model.h"

const Bounds& Model::getBounds() const {
    return bounds_;
}

void Model::computeBounds() {
    glm::vec3 min(FLT_MAX);
    glm::vec3 max(-FLT_MAX);

    for (const SubMesh& part : parts) {
        for (const Vertex& v : part.mesh.vertices) {
            min = glm::min(min, v.Position);
            max = glm::max(max, v.Position);
        }
    }

    bounds_.min = min;
    bounds_.max = max;
    bounds_.center = (min + max) * 0.5f;
    bounds_.size = max - min;
}

void Model::loadModel(std::string path) {
    struct gjModel *gjModel = gj_model_load(path.c_str());
    if (!gjModel) {
        return;
    }
    directory = path.substr(0, path.find_last_of('/'));
    if (gjModel->sceneIndex >= 0 && gjModel->sceneIndex < gjModel->sceneCount) {
        struct gjScene *scene = &gjModel->scenes[gjModel->sceneIndex];
        for (int i = 0; i < scene->nodeCount; i++) {
            processNode(scene->nodeIndices[i], gjModel);
        }
    }
    gj_model_free(gjModel);
}

void Model::processNode(int nodeIndex, struct gjModel *model) {
    if (nodeIndex < 0 || nodeIndex >= model->nodeCount) {
        return;
    }
    struct gjNode *node = &model->nodes[nodeIndex];
    for (int i = 0; i < node->meshCount; i++) {
        int meshIndex = node->meshIndices[i];
        if (meshIndex < 0 || meshIndex >= model->meshCount) {
            continue;
        }
        struct gjMesh *mesh = &model->meshes[meshIndex];
        SubMesh sm = processMesh(mesh, model);
        parts.push_back(sm);
        this->triCount += sm.mesh.triCount;
    }
    for (int i = 0; i < node->childCount; i++) {
        processNode(node->childIndices[i], model);
    }
}

SubMesh Model::processMesh(struct gjMesh *mesh, struct gjModel *model) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;

    for (int i = 0; i < mesh->vertexCount; i++) {
        Vertex vertex;
        glm::vec3 vector;
        vector.x = mesh->positions[i * 3 + 0];
        vector.y = mesh->positions[i * 3 + 1];
        vector.z = mesh->positions[i * 3 + 2];
        vertex.Position = vector;
        vector.x = mesh->normals[i * 3 + 0];
        vector.y = mesh->normals[i * 3 + 1];
        vector.z = mesh->normals[i * 3 + 2];
        vertex.Normal = vector;
        if (mesh->texcoords) {
            glm::vec2 vec;
            vec.x = mesh->texcoords[i * 2 + 0];
            vec.y = mesh->texcoords[i * 2 + 1];
            vertex.TexCoords = vec;
        } else {
            vertex.TexCoords = glm::vec2(0.0f, 0.0f);
        }
        vertices.push_back(vertex);
    }

    for (int i = 0; i < mesh->indexCount; i++) {
        indices.push_back(mesh->indices[i]);
    }

    glm::vec3 diffuseFallback(1.0f);
    glm::vec3 specularFallback(0.0f);
    Texture* diffuseMap = nullptr;
    Texture* specularMap = nullptr;
    Texture* alphaMap = nullptr;

    struct gjMaterial fallback = {};
    fallback.diffuse[0] = 1.f;
    fallback.diffuse[1] = 1.f;
    fallback.diffuse[2] = 1.f;
    fallback.transparency = 1.f;
    const struct gjMaterial *gjMaterial = &fallback;
    if (mesh->materialIndex >= 0 && mesh->materialIndex < model->materialCount) {
        gjMaterial = &model->materials[mesh->materialIndex];
    }

    if (gjMaterial->diffuseMap[0] != '\0') {
            Texture& dtex = assetManager->enqueImageLoad(
            gjMaterial->diffuseMap,
            directory + "/" + gjMaterial->diffuseMap,
            "diffuseMap"
        );
        diffuseMap = &dtex;
    }

    if (gjMaterial->specularMap[0] != '\0') {
        Texture& stex = assetManager->enqueImageLoad(
                gjMaterial->specularMap,
                directory + "/" + gjMaterial->specularMap,
                "specularMap"
                );
        specularMap = &stex;
    }

    if (gjMaterial->alphaMap[0] != '\0') {
        Texture& atex = assetManager->enqueImageLoad(
            gjMaterial->alphaMap,
            directory + "/" + gjMaterial->alphaMap,
            "alphaMap"
        );
        alphaMap = &atex;
    }

    diffuseFallback = glm::vec3(
        gjMaterial->diffuse[0],
        gjMaterial->diffuse[1],
        gjMaterial->diffuse[2]
    );

    specularFallback = glm::vec3(
        gjMaterial->specular[0],
        gjMaterial->specular[1],
        gjMaterial->specular[2]
    );

    // MTL `d` is dissolve/opacity. gj_model stores it as transparency.
    float opacity = gjMaterial->transparency;
    if (opacity <= 0.f || opacity > 1.f)
        opacity = 1.f;

    Mesh myMesh = Mesh(vertices, indices);
    myMesh.id = assetManager->allocateMeshId();
    Material& material = assetManager->getOrCreateMaterial(
        &assetManager->getShader("textured_mat"),
        diffuseMap,
        specularMap,
        alphaMap,
        diffuseFallback,
        specularFallback,
        opacity
    );

    SubMesh subMesh = {
        .mesh = myMesh,
        .material = &material,
    };

    return subMesh;
}

const std::vector<SubMesh>& Model::getParts() const {
    return parts;
}
