#pragma once
#include "mesh.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>

struct ModelPart
{
    Mesh mesh;
    unsigned int texture = 0;
    glm::vec3 color = glm::vec3(0.85f);
};

struct Model
{
    std::vector<ModelPart> parts;
};

Model loadModel(const std::string &path);
void deleteModel(Model &model);
