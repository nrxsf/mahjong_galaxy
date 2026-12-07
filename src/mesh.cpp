#include "mesh.h"
#include <glm/glm.hpp>
#include <cmath>
#include <vector>

static void pushVertex(std::vector<float> &v, glm::vec3 p, glm::vec3 n,
                       glm::vec2 uv)
{
    v.insert(v.end(), {p.x, p.y, p.z, n.x, n.y, n.z, uv.x, uv.y});
}

static void pushGridIndices(std::vector<unsigned int> &ind, unsigned int base,
                            int rows, int cols)
{
    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < cols; ++j)
        {
            unsigned int r1 = base + i * (cols + 1) + j;
            unsigned int r2 = r1 + cols + 1;
            ind.insert(ind.end(), {r1, r2, r1 + 1, r1 + 1, r2, r2 + 1});
        }
    }
}

static Mesh uploadMesh(const std::vector<float> &vertices,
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

Mesh createRoundedBoxMesh(float sx, float sy, float sz, float radius, int segs)
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    glm::vec3 half(sx * 0.5f, sy * 0.5f, sz * 0.5f);
    glm::vec3 inner = half - glm::vec3(radius);

    for (int axis = 0; axis < 3; ++axis)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            int u = (axis + 1) % 3;
            int v = (axis + 2) % 3;
            if (s < 0)
                std::swap(u, v);

            auto samples = [&](int a)
            {
                std::vector<float> t;
                for (int i = 0; i <= segs; ++i)
                    t.push_back(-half[a] + radius * i / segs);
                for (int i = 0; i <= segs; ++i)
                    t.push_back(inner[a] + radius * i / segs);
                return t;
            };
            std::vector<float> tu = samples(u), tv = samples(v);
            unsigned int base = vertices.size() / 8;

            for (float a : tu)
            {
                for (float b : tv)
                {
                    glm::vec3 p(0.0f);
                    p[axis] = s * half[axis];
                    p[u] = a;
                    p[v] = b;
                    glm::vec3 c = glm::clamp(p, -inner, inner);
                    glm::vec3 n = glm::normalize(p - c);
                    glm::vec2 uv(a / (2.0f * half[u]) + 0.5f,
                                 b / (2.0f * half[v]) + 0.5f);
                    pushVertex(vertices, c + n * radius, n, uv);
                }
            }
            pushGridIndices(indices, base, tu.size() - 1, tv.size() - 1);
        }
    }
    return uploadMesh(vertices, indices);
}

Mesh createQuadMesh(float width, float height)
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices = {0, 1, 2, 0, 2, 3};
    float w = width * 0.5f, h = height * 0.5f;
    glm::vec3 n(0.0f, -1.0f, 0.0f);
    pushVertex(vertices, {-w, 0.0f, -h}, n, {0.0f, 0.0f});
    pushVertex(vertices, {w, 0.0f, -h}, n, {1.0f, 0.0f});
    pushVertex(vertices, {w, 0.0f, h}, n, {1.0f, 1.0f});
    pushVertex(vertices, {-w, 0.0f, h}, n, {0.0f, 1.0f});
    return uploadMesh(vertices, indices);
}

Mesh createTorusMesh(float majorRadius, float minorRadius, int majorSegs,
                     int minorSegs)
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    const float PI = 3.14159265359f;

    for (int i = 0; i <= majorSegs; ++i)
    {
        float theta = (float)i / majorSegs * 2.0f * PI;
        for (int j = 0; j <= minorSegs; ++j)
        {
            float phi = (float)j / minorSegs * 2.0f * PI;
            glm::vec3 n(std::cos(phi) * std::cos(theta),
                        std::cos(phi) * std::sin(theta), std::sin(phi));
            glm::vec3 center(majorRadius * std::cos(theta),
                             majorRadius * std::sin(theta), 0.0f);
            pushVertex(vertices, center + n * minorRadius, n,
                       glm::vec2((float)i / majorSegs, (float)j / minorSegs));
        }
    }
    pushGridIndices(indices, 0, majorSegs, minorSegs);
    return uploadMesh(vertices, indices);
}

Mesh createSphereMesh(float radius, int stacks, int slices)
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    const float PI = 3.14159265359f;

    for (int i = 0; i <= stacks; ++i)
    {
        float v = (float)i / stacks;
        float phi = v * PI;
        for (int j = 0; j <= slices; ++j)
        {
            float u = (float)j / slices;
            float theta = u * 2.0f * PI;
            glm::vec3 n(std::sin(phi) * std::cos(theta),
                        std::sin(phi) * std::sin(theta), std::cos(phi));
            pushVertex(vertices, n * radius, n, glm::vec2(u, 1.0f - v));
        }
    }
    pushGridIndices(indices, 0, stacks, slices);
    return uploadMesh(vertices, indices);
}

Mesh createCubeMesh()
{
    const float p[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
                           {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}};
    std::vector<float> vertices;
    for (int i = 0; i < 8; ++i)
        pushVertex(vertices, {p[i][0], p[i][1], p[i][2]}, {0, 0, 1}, {0, 0});

    std::vector<unsigned int> indices = {0, 1, 2, 0, 2, 3, 4, 6, 5, 4, 7, 6,
                                         0, 4, 5, 0, 5, 1, 3, 2, 6, 3, 6, 7,
                                         0, 3, 7, 0, 7, 4, 1, 5, 6, 1, 6, 2};
    return uploadMesh(vertices, indices);
}

void drawMesh(const Mesh &mesh)
{
    glBindVertexArray(mesh.VAO);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void deleteMesh(Mesh &mesh)
{
    glDeleteVertexArrays(1, &mesh.VAO);
    glDeleteBuffers(1, &mesh.VBO);
    glDeleteBuffers(1, &mesh.EBO);
}
