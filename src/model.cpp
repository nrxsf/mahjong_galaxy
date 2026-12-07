
#include "model.h"
#include "texture.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <iostream>

static Mesh uploadPartMesh(const std::vector<float> &vertices,
                           const std::vector<unsigned int> &indices)
{
    Mesh mesh;
    mesh.indexCount = indices.size();
    glGenVertexArrays(1, &mesh.VAO);
    glGenBuffers(1, &mesh.VBO);
    glGenBuffers(1, &mesh.EBO);

    glBindVertexArray(mesh.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float),
                 vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                 indices.data(), GL_STATIC_DRAW);

    const int stride = 8 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
                          (void *)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    return mesh;
}

static ModelPart processMesh(aiMesh *aiM, const aiScene *scene,
                             const std::string &dir)
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(aiM->mNumVertices * 8);

    for (unsigned int i = 0; i < aiM->mNumVertices; ++i)
    {
        aiVector3D p = aiM->mVertices[i];
        aiVector3D n =
            aiM->HasNormals() ? aiM->mNormals[i] : aiVector3D(0, 0, 1);
        float u = aiM->mTextureCoords[0] ? aiM->mTextureCoords[0][i].x : 0.0f;
        float v = aiM->mTextureCoords[0] ? aiM->mTextureCoords[0][i].y : 0.0f;
        vertices.insert(vertices.end(), {p.x, p.y, p.z, n.x, n.y, n.z, u, v});
    }

    for (unsigned int i = 0; i < aiM->mNumFaces; ++i)
    {
        const aiFace &f = aiM->mFaces[i];
        for (unsigned int j = 0; j < f.mNumIndices; ++j)
            indices.push_back(f.mIndices[j]);
    }

    ModelPart part;
    part.mesh = uploadPartMesh(vertices, indices);

    if (aiM->mMaterialIndex >= 0)
    {
        aiMaterial *mat = scene->mMaterials[aiM->mMaterialIndex];
        aiColor3D diffuse(0.85f, 0.85f, 0.85f);
        if (mat->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse) == AI_SUCCESS)
            part.color = glm::vec3(diffuse.r, diffuse.g, diffuse.b);

        if (mat->GetTextureCount(aiTextureType_DIFFUSE) > 0)
        {
            aiString texName;
            mat->GetTexture(aiTextureType_DIFFUSE, 0, &texName);
            std::string rel = dir + "/" + texName.C_Str();
            part.texture = loadTexture(rel.c_str(), true);
        }
    }
    return part;
}

static void processNode(aiNode *node, const aiScene *scene,
                        const std::string &dir, Model &out)
{
    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
        out.parts.push_back(
            processMesh(scene->mMeshes[node->mMeshes[i]], scene, dir));
    for (unsigned int i = 0; i < node->mNumChildren; ++i)
        processNode(node->mChildren[i], scene, dir, out);
}

Model loadModel(const std::string &path)
{
    Model model;
    std::string full = std::string(ASSET_DIR) + "/" + path;
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(
        full, aiProcess_Triangulate | aiProcess_GenSmoothNormals);

    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
        !scene->mRootNode)
    {
        std::cout << "Assimp error: " << importer.GetErrorString() << std::endl;
        return model;
    }

    size_t slash = path.find_last_of('/');
    std::string dir = (slash == std::string::npos) ? "" : path.substr(0, slash);
    processNode(scene->mRootNode, scene, dir, model);
    return model;
}

void deleteModel(Model &model)
{
    for (ModelPart &p : model.parts)
    {
        deleteMesh(p.mesh);
        if (p.texture)
            glDeleteTextures(1, &p.texture);
    }
    model.parts.clear();
}
