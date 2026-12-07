#pragma once
#include <glad/glad.h>

struct Mesh
{
    unsigned int VAO = 0, VBO = 0, EBO = 0;
    unsigned int indexCount = 0;
};

Mesh createRoundedBoxMesh(float sx, float sy, float sz, float radius, int segs);
Mesh createQuadMesh(float width, float height);
Mesh createTorusMesh(float majorRadius, float minorRadius, int majorSegs,
                     int minorSegs);
Mesh createSphereMesh(float radius, int stacks, int slices);
Mesh createCubeMesh();
void drawMesh(const Mesh &mesh);
void deleteMesh(Mesh &mesh);
