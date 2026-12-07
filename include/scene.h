#pragma once
#include <glm/glm.hpp>
#include <vector>
#include "mesh.h"
#include "model.h"
#include "game.h"

struct Scene
{
    Mesh tile;
    Mesh back;
    Mesh face;
    Mesh die;
    Mesh table;
    Mesh felt;
    Mesh compass;
    Mesh moon;
    Mesh leg;
    Mesh floor;
    Mesh skyboxMesh;
    Model lantern;

    std::vector<TileInstance> pieces;

    unsigned int tiles[TILE_TYPE_COUNT] = {0};
    unsigned int dieFaces[6] = {0};
    unsigned int woodTex = 0;
    unsigned int feltTex = 0;
    unsigned int moonTex = 0;
    unsigned int stoneTex = 0;
    unsigned int skyboxTex = 0;

    unsigned int depthMapFBO = 0;
    unsigned int depthCubemap = 0;
    unsigned int cornerDepthFBO[4] = {0, 0, 0, 0};
    unsigned int cornerDepthCubemap[4] = {0, 0, 0, 0};
    unsigned int dirDepthFBO = 0;
    unsigned int dirDepthMap = 0;

    unsigned int program = 0;
    int modelLoc = -1;
    int colorLoc = -1;
    int emissiveLoc = -1;
    int texModeLoc = -1;
    int uvScaleLoc = -1;
    int specStrengthLoc = -1;
};

struct LightState
{
    bool moon = true;
    bool compass = true;
    bool lanterns = true;
};

void initScene(Scene &s, unsigned int program);
void drawScene(const Scene &s, float time, float wall,
               const LightState &lights);
void drawTileOutlines(const Scene &s, unsigned int outlineProgram, float time,
                      float wall);
void drawShadowCasters(const Scene &s, unsigned int shadowProgram, float time,
                       float wall, bool includeCenter = true,
                       bool includeLanterns = true);
void drawSkybox(const Scene &s, unsigned int skyProgram, const glm::mat4 &view,
                const glm::mat4 &projection);
void deleteScene(Scene &s);

glm::vec3 planetPosition(int i, float time, float wall);
glm::vec3 getCenterLightPos(float wall);
