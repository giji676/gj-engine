#pragma once

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <glad/glad.h>

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

class Mesh {
public:
    uint32_t id = 0;

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    glm::vec3 bmin, bmax, center;

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices) {
        this->vertices = vertices;
        this->indices = indices;
        this->triCount = indices.size() / 3;
        comuteBounds();
        setupMeshGPU();
    }

    void comuteBounds();

    void draw() const;
    uint32_t triCount;

private:
    GLuint VAO, VBO, EBO;
    void setupMeshGPU();
};
