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
    processScene(&gjModel->scenes[gjModel->sceneIndex], gjModel);
    // processNode(&gjModel->root, gjModel);
}

void Model::processScene(struct gjScene *scene, struct gjModel *model) {
    for (int i = 0; i < scene->nodeCount; i++) {
        processNode(&model->nodes[scene->nodeIndices[i]], model);
    }
}

void Model::processNode(struct gjNode *node, struct gjModel *model) {
    for (int i = 0; i < node->meshCount; i++) {
        int meshIndex = node->meshIndices[i];
        struct gjMesh *mesh = &model->meshes[meshIndex];
        SubMesh sm = processMesh(mesh, model);
        parts.push_back(sm);
        this->triCount += sm.mesh.triCount;
    }
    for (int i = 0; i < node->childCount; i++) {
        processNode(&model->nodes[node->childIndices[i]], model);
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

    // TODO: indexCount/indicies invalid
    for (int i = 0; i < mesh->indexCount; i++) {
        indices.push_back(mesh->indices[i]);
    }

    glm::vec3 diffuseFallback(1.0f);
    glm::vec3 specularFallback(0.0f);
    Texture* diffuseMap = nullptr;
    Texture* specularMap = nullptr;
    Texture* alphaMap = nullptr;

    struct gjMaterial gjMaterial;
    if (mesh->materialIndex > 0) {
        gjMaterial = model->materials[mesh->materialIndex];

        if (gjMaterial.diffuseMap[0] != '\0') {
            Texture& dtex = assetManager->enqueImageLoad(
                    gjMaterial.diffuseMap,
                    directory + "/" + gjMaterial.diffuseMap,
                    "diffuseMap"
                    );
            diffuseMap = &dtex;
        }

        if (gjMaterial.specularMap[0] != '\0') {
            Texture& stex = assetManager->enqueImageLoad(
                    gjMaterial.specularMap,
                    directory + "/" + gjMaterial.specularMap,
                    "specularMap"
                    );
            specularMap = &stex;
        }

        if (gjMaterial.alphaMap[0] != '\0') {
            Texture& atex = assetManager->enqueImageLoad(
                    gjMaterial.alphaMap,
                    directory + "/" + gjMaterial.alphaMap,
                    "alphaMap"
                    );
            alphaMap = &atex;
        }
    }

    diffuseFallback = glm::vec3(
        gjMaterial.diffuse[0],
        gjMaterial.diffuse[1],
        gjMaterial.diffuse[2]
    );

    specularFallback = glm::vec3(
        gjMaterial.specular[0],
        gjMaterial.specular[1],
        gjMaterial.specular[2]
    );

    // MTL `d` is dissolve/opacity. gj_model stores it as transparency.
    float opacity = gjMaterial.transparency;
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
