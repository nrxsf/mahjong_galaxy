#include "scene.h"
#include "texture.h"
#include <string>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>

const float LEG_H = 9.5f;
const float FLOOR_Z = TABLE_Z - 0.9f - LEG_H;
const int JUPITER = 4;
const int SATURN = 5;
const int JUPITER_TILES = 14;
const int SATURN_RING_TILES = 24;

static const char *TILE_NAMES[TILE_TYPE_COUNT] = {
    "Man1", "Man2", "Man3", "Man4", "Man5", "Man6",  "Man7", "Man8", "Man9",
    "Pin1", "Pin2", "Pin3", "Pin4", "Pin5", "Pin6",  "Pin7", "Pin8", "Pin9",
    "Sou1", "Sou2", "Sou3", "Sou4", "Sou5", "Sou6",  "Sou7", "Sou8", "Sou9",
    "Ton",  "Nan",  "Shaa", "Pei",  "Haku", "Hatsu", "Chun"};

struct Planet
{
    float orbit, speed, spin, tilt, scale, phase;
    int moons;
};

static const Planet planets[PLANET_COUNT] = {
    {4.5f, 0.80f, 1.0f, 2.0f, 0.55f, 0.3f, 0},
    {6.2f, 0.62f, -0.5f, 25.0f, 0.70f, 2.1f, 0},
    {8.2f, 0.50f, 1.5f, 23.0f, 0.75f, 4.0f, 1},
    {10.5f, 0.40f, 1.4f, 25.0f, 0.65f, 5.4f, 2},
    {14.2f, 0.27f, 2.2f, 3.0f, 1.15f, 1.2f, 3},
    {18.6f, 0.21f, 2.0f, 27.0f, 1.00f, 3.3f, 1},
    {22.0f, 0.16f, -1.2f, 80.0f, 0.85f, 0.9f, 1},
    {25.0f, 0.12f, 1.3f, 28.0f, 0.85f, 4.8f, 1}};

static const glm::vec2 CORNERS[4] = {
    {-11.2f, -11.2f}, {11.2f, -11.2f}, {11.2f, 11.2f}, {-11.2f, 11.2f}};
static const glm::vec2 LEG_OFFSETS[4] = {
    {-11.6f, -11.6f}, {11.6f, -11.6f}, {11.6f, 11.6f}, {-11.6f, 11.6f}};
static const glm::vec3 DIE_OFFSETS[2] = {{-0.32f, -0.15f, 0.28f},
                                         {0.34f, 0.20f, 0.28f}};
static const float DIE_YAW[2] = {0.35f, -0.55f};

static unsigned int createDieFaceTexture(int pips)
{
    const int N = 128;
    std::vector<unsigned char> img(N * N * 4, 0);

    static const std::vector<glm::vec2> layouts[6] = {
        {{0.5f, 0.5f}},
        {{0.28f, 0.28f}, {0.72f, 0.72f}},
        {{0.25f, 0.25f}, {0.5f, 0.5f}, {0.75f, 0.75f}},
        {{0.28f, 0.28f}, {0.72f, 0.28f}, {0.28f, 0.72f}, {0.72f, 0.72f}},
        {{0.25f, 0.25f},
         {0.75f, 0.25f},
         {0.5f, 0.5f},
         {0.25f, 0.75f},
         {0.75f, 0.75f}},
        {{0.28f, 0.22f},
         {0.72f, 0.22f},
         {0.28f, 0.5f},
         {0.72f, 0.5f},
         {0.28f, 0.78f},
         {0.72f, 0.78f}}};

    bool isRed = (pips == 1 || pips == 4);
    float rad = (pips == 1) ? 0.16f : 0.10f;

    for (int y = 0; y < N; ++y)
    {
        for (int x = 0; x < N; ++x)
        {
            glm::vec2 uv((x + 0.5f) / N, (y + 0.5f) / N);
            for (const glm::vec2 &p : layouts[pips - 1])
            {
                if (glm::distance(uv, p) <= rad)
                {
                    int idx = (y * N + x) * 4;
                    img[idx + 0] = isRed ? 200 : 25;
                    img[idx + 1] = isRed ? 25 : 25;
                    img[idx + 2] = isRed ? 25 : 30;
                    img[idx + 3] = 255;
                    break;
                }
            }
        }
    }

    unsigned int id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 img.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return id;
}

struct Xform
{
    glm::vec3 pos;
    glm::quat rot;
    float scale;
};

static glm::mat4 toMatrix(const Xform &x)
{
    glm::mat4 m = glm::translate(glm::mat4(1.0f), x.pos);
    m *= glm::mat4_cast(x.rot);
    return glm::scale(m, glm::vec3(x.scale));
}

static glm::vec3 orbitPos(int planet, float time)
{
    const Planet &p = planets[planet];
    float a = p.phase + time * p.speed;
    return glm::vec3(p.orbit * std::cos(a), p.orbit * std::sin(a), 0.0f);
}

static Xform spaceXform(const TileInstance &t, float time)
{
    const glm::vec3 axisZ(0.0f, 0.0f, 1.0f);
    switch (t.role)
    {
    case ROLE_PLANET:
    {
        const Planet &p = planets[t.slot];
        glm::quat rot =
            glm::angleAxis(glm::radians(p.tilt), glm::vec3(0.0f, 1.0f, 0.0f)) *
            glm::angleAxis(time * p.spin, axisZ);
        return {orbitPos(t.slot, time), rot, p.scale};
    }
    case ROLE_JUPITER:
    {
        float angle = time * 0.7f + (2.0f * PI * t.slot) / JUPITER_TILES;
        glm::vec3 pos =
            orbitPos(JUPITER, time) +
            glm::vec3(1.65f * std::cos(angle), 1.65f * std::sin(angle), 0.0f);
        return {pos, glm::angleAxis(angle + PI * 0.5f, axisZ), 0.35f};
    }
    case ROLE_MOON:
    {
        float angle = time * (1.8f - 0.35f * t.slot) + t.slot * 2.1f;
        float r = 0.85f + 0.22f * t.slot;
        glm::vec3 pos =
            orbitPos(t.parent, time) +
            glm::vec3(r * std::cos(angle), r * std::sin(angle), 0.12f * t.slot);
        glm::quat rot = glm::angleAxis(
            time * 2.5f + t.seed, glm::normalize(glm::vec3(1.0f, 1.0f, 0.0f)));
        return {pos, rot, 0.26f};
    }
    case ROLE_RING:
    {
        glm::quat tilt =
            glm::angleAxis(glm::radians(27.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        float angle = time * 0.9f + (2.0f * PI * t.slot) / SATURN_RING_TILES;
        glm::vec3 local(1.45f * std::cos(angle), 1.45f * std::sin(angle), 0.0f);
        return {orbitPos(SATURN, time) + tilt * local,
                tilt * glm::angleAxis(angle + PI * 0.5f, axisZ), 0.24f};
    }
    default:
    {
        float a = t.seed * 2.39996f + time * 0.10f;
        float radius = 29.0f + 1.4f * std::sin(t.seed * 12.7f);
        glm::vec3 pos(radius * std::cos(a), radius * std::sin(a),
                      0.55f * std::sin(t.seed * 5.3f));
        glm::quat rot = glm::angleAxis(
            time * 1.5f + t.seed, glm::normalize(glm::vec3(1.0f, 0.5f, 0.3f)));
        return {pos, rot, 0.22f};
    }
    }
}

static Xform placeTile(const TileInstance &t, float time, float wall)
{
    Xform s = spaceXform(t, time);
    Xform r;
    r.pos = glm::mix(s.pos, t.tablePos, wall);
    r.pos.z += std::sin(wall * PI) * t.arc;
    r.rot = glm::slerp(s.rot, t.tableRot, wall);
    r.scale = glm::mix(s.scale, t.tableScale, wall);
    return r;
}

glm::vec3 planetPosition(int i, float time, float wall)
{
    return placeTile(makePlanetPiece(i, 0), time, wall).pos;
}

static void assignOrbits(std::vector<TileInstance> &pieces)
{
    int moonsTotal = 0;
    for (const Planet &p : planets)
        moonsTotal += p.moons;

    int idx = 0;
    for (TileInstance &t : pieces)
    {
        if (t.role != ROLE_FREE)
            continue;
        t.seed = idx;
        if (idx < moonsTotal)
        {
            int rem = idx;
            for (int pi = 0; pi < PLANET_COUNT; ++pi)
            {
                if (rem < planets[pi].moons)
                {
                    t.role = ROLE_MOON;
                    t.parent = pi;
                    t.slot = rem;
                    break;
                }
                rem -= planets[pi].moons;
            }
        }
        else if (idx < moonsTotal + SATURN_RING_TILES)
        {
            t.role = ROLE_RING;
            t.slot = idx - moonsTotal;
        }
        else
        {
            t.role = ROLE_BELT;
        }
        ++idx;
    }
}

static glm::mat4 compassMatrix(float time, float wall)
{
    glm::vec3 orbitPos(0.0f, 0.0f, 0.0f);
    glm::vec3 tablePos(0.0f, 0.0f, TABLE_Z + 0.12f);
    glm::quat orbitRot =
        glm::angleAxis(time * 0.35f, glm::vec3(0.0f, 0.0f, 1.0f)) *
        glm::angleAxis(glm::radians(20.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    glm::mat4 m =
        glm::translate(glm::mat4(1.0f), glm::mix(orbitPos, tablePos, wall));
    m *= glm::mat4_cast(
        glm::slerp(orbitRot, glm::quat(1.0f, 0.0f, 0.0f, 0.0f), wall));
    return m;
}

static glm::mat4 dieMatrix(const glm::mat4 &compass, int d, float time,
                           float wall)
{
    glm::mat4 dm = glm::translate(
        compass, DIE_OFFSETS[d] + glm::vec3(0.0f, 0.0f, (1.0f - wall) * 0.25f));
    dm = glm::rotate(dm, DIE_YAW[d] + time * 1.4f * (1.0f - wall),
                     glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::scale(dm, glm::vec3(1.5f));
}

static glm::mat4 lanternMatrix(int i)
{
    glm::mat4 lm = glm::translate(
        glm::mat4(1.0f), glm::vec3(CORNERS[i].x, CORNERS[i].y, TABLE_Z + 2.6f));
    lm = glm::rotate(lm, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    return glm::scale(lm, glm::vec3(3.5f));
}

static glm::mat4 legMatrix(int i)
{
    return glm::translate(
        glm::mat4(1.0f),
        glm::vec3(LEG_OFFSETS[i].x, LEG_OFFSETS[i].y, FLOOR_Z + LEG_H * 0.5f));
}

void initScene(Scene &s, unsigned int program)
{
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "tex"), 0);
    for (int i = 0; i < 5; ++i)
    {
        std::string name = "depthMaps[" + std::to_string(i) + "]";
        glUniform1i(glGetUniformLocation(program, name.c_str()), i + 1);
    }
    glUniform1i(glGetUniformLocation(program, "dirDepthMap"), 6);

    const unsigned int SHADOW_SIZE = 2048;
    glGenFramebuffers(1, &s.depthMapFBO);
    glGenTextures(1, &s.depthCubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, s.depthCubemap);
    for (unsigned int i = 0; i < 6; ++i)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT,
                     SHADOW_SIZE, SHADOW_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT,
                     nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindFramebuffer(GL_FRAMEBUFFER, s.depthMapFBO);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, s.depthCubemap,
                         0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    const unsigned int CORNER_SHADOW_SIZE = 2048;
    glGenFramebuffers(4, s.cornerDepthFBO);
    glGenTextures(4, s.cornerDepthCubemap);
    for (int c = 0; c < 4; ++c)
    {
        glBindTexture(GL_TEXTURE_CUBE_MAP, s.cornerDepthCubemap[c]);
        for (unsigned int i = 0; i < 6; ++i)
        {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
                         GL_DEPTH_COMPONENT, CORNER_SHADOW_SIZE,
                         CORNER_SHADOW_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT,
                         nullptr);
        }
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S,
                        GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T,
                        GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R,
                        GL_CLAMP_TO_EDGE);

        glBindFramebuffer(GL_FRAMEBUFFER, s.cornerDepthFBO[c]);
        glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                             s.cornerDepthCubemap[c], 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    const unsigned int DIR_SHADOW_SIZE = 4096;
    glGenFramebuffers(1, &s.dirDepthFBO);
    glGenTextures(1, &s.dirDepthMap);
    glBindTexture(GL_TEXTURE_2D, s.dirDepthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, DIR_SHADOW_SIZE,
                 DIR_SHADOW_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, s.dirDepthFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                           s.dirDepthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    for (int i = 0; i < 6; ++i)
        s.dieFaces[i] = createDieFaceTexture(i + 1);

    s.tile = createRoundedBoxMesh(TILE_W, TILE_D, TILE_H, 0.09f, 5);
    s.back = createRoundedBoxMesh(TILE_W, TILE_D * 0.4f, TILE_H, 0.085f, 5);
    s.face = createQuadMesh(0.63f, 0.84f);
    s.die = createRoundedBoxMesh(0.22f, 0.22f, 0.22f, 0.05f, 4);
    s.table = createRoundedBoxMesh(27.0f, 27.0f, 0.8f, 0.3f, 4);
    s.felt = createRoundedBoxMesh(25.0f, 25.0f, 0.1f, 0.04f, 3);
    s.compass = createRoundedBoxMesh(3.4f, 3.4f, 0.24f, 0.08f, 4);
    s.moon = createSphereMesh(3.2f, 24, 36);
    s.leg = createRoundedBoxMesh(1.3f, 1.3f, LEG_H, 0.12f, 4);
    s.floor = createRoundedBoxMesh(50.0f, 50.0f, 0.8f, 0.15f, 3);

    s.skyboxMesh = createCubeMesh();
    s.skyboxTex = loadEquirectangularCubemap("textures/space.jpg");

    s.program = program;
    s.modelLoc = glGetUniformLocation(program, "model");
    s.colorLoc = glGetUniformLocation(program, "newColor");
    s.emissiveLoc = glGetUniformLocation(program, "emissive");
    s.texModeLoc = glGetUniformLocation(program, "texMode");
    s.uvScaleLoc = glGetUniformLocation(program, "uvScale");
    s.specStrengthLoc = glGetUniformLocation(program, "specStrength");

    for (int i = 0; i < TILE_TYPE_COUNT; ++i)
    {
        std::string path = std::string("tiles/") + TILE_NAMES[i] + ".png";
        s.tiles[i] = loadTexture(path.c_str(), false);
    }

    s.lantern = loadModel("models/lantern/lantern.gltf");
    s.moonTex = loadTexture("textures/moon.jpg", false);
    s.woodTex = loadTexture("textures/wood.jpg", true);
    s.feltTex = loadTexture("textures/felt.jpg", true);
    s.stoneTex = loadTexture("textures/stone.jpg", true);

    s.pieces = dealGame();
    assignOrbits(s.pieces);
}

void drawSkybox(const Scene &s, unsigned int skyProgram, const glm::mat4 &view,
                const glm::mat4 &projection)
{
    glDepthFunc(GL_LEQUAL);
    glUseProgram(skyProgram);
    glm::mat4 viewNoTranslate = glm::mat4(glm::mat3(view));
    glUniformMatrix4fv(glGetUniformLocation(skyProgram, "view"), 1, GL_FALSE,
                       glm::value_ptr(viewNoTranslate));
    glUniformMatrix4fv(glGetUniformLocation(skyProgram, "projection"), 1,
                       GL_FALSE, glm::value_ptr(projection));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, s.skyboxTex);
    drawMesh(s.skyboxMesh);
    glDepthFunc(GL_LESS);
}

static void drawObject(const Scene &s, const Mesh &mesh, const glm::mat4 &model,
                       glm::vec3 color, float emissive = 0.0f,
                       unsigned int texture = 0, int texMode = 1,
                       float uvScale = 1.0f, float specStrength = 0.25f)
{
    glUniform1i(s.texModeLoc, texture ? texMode : 0);
    glUniform1f(s.uvScaleLoc, uvScale);
    glUniform1f(s.specStrengthLoc, specStrength);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniformMatrix4fv(s.modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniform4f(s.colorLoc, color.r, color.g, color.b, 1.0f);
    glUniform1f(s.emissiveLoc, emissive);
    drawMesh(mesh);
}

static void drawModel(const Scene &s, const Model &model,
                      const glm::mat4 &matrix, float emissive = 0.0f)
{
    for (const ModelPart &p : model.parts)
        drawObject(s, p.mesh, matrix, p.color, emissive, p.texture, 1, 1.0f,
                   0.12f);
}

static void drawTile(const Scene &s, const glm::mat4 &model, int stencilRef,
                     float emissive = 0.0f)
{
    glStencilFunc(GL_ALWAYS, stencilRef, 0xFF);
    glStencilMask(0xFF);

    drawObject(s, s.tile, model, glm::vec3(0.93f, 0.90f, 0.80f), emissive, 0, 1,
               1.0f, 0.35f);
    glm::mat4 back =
        glm::translate(model, glm::vec3(0.0f, TILE_D * 0.31f, 0.0f));
    back = glm::scale(back, glm::vec3(1.012f, 1.0f, 1.012f));
    drawObject(s, s.back, back, glm::vec3(0.08f, 0.50f, 0.32f), emissive, 0, 1,
               1.0f, 0.35f);

    glStencilMask(0x00);
}

static void drawFace(const Scene &s, const glm::mat4 &tile,
                     unsigned int texture, float emissive = 0.0f)
{
    if (!texture)
        return;
    glm::mat4 m =
        glm::translate(tile, glm::vec3(0.0f, -TILE_D * 0.5f - 0.004f, 0.0f));
    drawObject(s, s.face, m, glm::vec3(1.0f), emissive, texture, 2, 1.0f,
               0.06f);
}

static void drawDie(const Scene &s, const glm::mat4 &model,
                    float emissive = 0.0f)
{
    drawObject(s, s.die, model, glm::vec3(0.96f, 0.94f, 0.88f), emissive, 0, 1,
               1.0f, 0.35f);

    const float off = 0.113f;
    const glm::vec3 sx(0.26f, 1.0f, 0.195f);

    struct FaceXform
    {
        glm::vec3 axis;
        float deg;
        int tex;
    };
    const FaceXform sides[6] = {{{1, 0, 0}, -90.0f, 0}, {{1, 0, 0}, 90.0f, 5},
                                {{0, 0, 1}, 0.0f, 1},   {{0, 0, 1}, 180.0f, 4},
                                {{0, 0, 1}, 90.0f, 2},  {{0, 0, 1}, -90.0f, 3}};

    for (const auto &f : sides)
    {
        glm::mat4 m = glm::rotate(model, glm::radians(f.deg), f.axis);
        m = glm::translate(m, glm::vec3(0.0f, -off, 0.0f));
        m = glm::scale(m, sx);
        drawObject(s, s.face, m, glm::vec3(1.0f), emissive, s.dieFaces[f.tex],
                   2, 1.0f, 0.35f);
    }
}

void drawTileOutlines(const Scene &s, unsigned int outlineProgram, float time,
                      float wall)
{
    float lift = 1.0f - wall;
    if (lift < 0.01f)
        return;

    glStencilFunc(GL_EQUAL, 0, 0x04);
    glStencilMask(0x00);
    glDepthMask(GL_FALSE);

    glUseProgram(outlineProgram);
    int modelLoc = glGetUniformLocation(outlineProgram, "model");

    glUniform1f(glGetUniformLocation(outlineProgram, "time"), time);
    glUniform1f(glGetUniformLocation(outlineProgram, "outlinePixels"),
                3.0f * lift);

    auto drawOutline = [&](const Mesh &mesh, const glm::mat4 &m)
    {
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(m));
        drawMesh(mesh);
    };

    glm::mat4 compass = compassMatrix(time, wall);
    drawOutline(s.compass, compass);

    glStencilFunc(GL_EQUAL, 0, 0x02);
    for (int d = 0; d < 2; ++d)
        drawOutline(s.die, dieMatrix(compass, d, time, wall));

    for (size_t i = 0; i < s.pieces.size(); ++i)
    {
        const TileInstance &t = s.pieces[i];
        int ref = int(i % 240) + 10;
        glStencilFunc(GL_NOTEQUAL, ref, 0xFF);
        drawOutline(s.tile, toMatrix(placeTile(t, time, wall)));
    }

    glDepthMask(GL_TRUE);
    glStencilMask(0xFF);
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
}

static void setPointLight(unsigned int program, int idx, glm::vec3 pos,
                          glm::vec3 color, float linear, float quadratic)
{
    std::string base = "pointLights[" + std::to_string(idx) + "].";
    glUniform3fv(glGetUniformLocation(program, (base + "position").c_str()), 1,
                 glm::value_ptr(pos));
    glUniform3fv(glGetUniformLocation(program, (base + "color").c_str()), 1,
                 glm::value_ptr(color));
    glUniform1f(glGetUniformLocation(program, (base + "constant").c_str()),
                1.0f);
    glUniform1f(glGetUniformLocation(program, (base + "linear").c_str()),
                linear);
    glUniform1f(glGetUniformLocation(program, (base + "quadratic").c_str()),
                quadratic);
}

glm::vec3 getCenterLightPos(float wall)
{
    return glm::mix(glm::vec3(0.0f, 0.0f, 0.6f),
                    glm::vec3(0.0f, 0.0f, TABLE_Z + 2.4f), wall);
}

void drawScene(const Scene &s, float time, float wall, const LightState &lights)
{
    glStencilMask(0x00);

    glm::vec3 moonColor =
        lights.moon ? glm::vec3(0.48f, 0.44f, 0.6f) : glm::vec3(0.0f);
    glUniform3f(glGetUniformLocation(s.program, "moonLight.direction"), -0.4f,
                0.3f, -1.0f);
    glUniform3fv(glGetUniformLocation(s.program, "moonLight.color"), 1,
                 glm::value_ptr(moonColor));

    glm::vec3 centerLightPos = getCenterLightPos(wall);
    glm::vec3 centerColor = lights.compass
                                ? glm::mix(glm::vec3(1.5f, 0.90f, 0.50f),
                                           glm::vec3(1.35f, 1.05f, 0.72f), wall)
                                : glm::vec3(0.0f);
    setPointLight(s.program, 0, centerLightPos, centerColor, 0.055f, 0.009f);

    for (int i = 0; i < 4; ++i)
    {
        float flicker =
            lights.lanterns
                ? (0.92f +
                   0.08f * std::sin(time * (5.0f + i * 1.7f) + i * 2.0f))
                : 0.0f;
        glm::vec3 lightPos(CORNERS[i].x, CORNERS[i].y, TABLE_Z + 1.25f);

        setPointLight(s.program, i + 1, lightPos,
                      glm::vec3(1.25f, 0.72f, 0.28f) * flicker, 0.055f,
                      0.0085f);

        glm::mat4 bulb = glm::translate(glm::mat4(1.0f), lightPos);
        bulb = glm::scale(bulb, glm::vec3(0.08f));
        drawObject(s, s.moon, bulb,
                   lights.lanterns ? glm::vec3(1.0f, 0.85f, 0.45f)
                                   : glm::vec3(0.15f),
                   lights.lanterns ? 1.0f : 0.0f, 0, 1, 1.0f, 0.0f);

        drawModel(s, s.lantern, lanternMatrix(i),
                  lights.lanterns ? (0.95f * flicker) : 0.0f);
    }

    glm::mat4 m =
        glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, TABLE_Z - 0.5f));
    drawObject(s, s.table, m, glm::vec3(0.36f, 0.19f, 0.09f), 0.0f, s.woodTex,
               1, 3.0f, 0.05f);
    m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, TABLE_Z - 0.03f));
    drawObject(s, s.felt, m, glm::vec3(0.05f, 0.30f, 0.18f), 0.0f, s.feltTex, 1,
               6.0f, 0.0f);

    glm::mat4 floorM =
        glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, FLOOR_Z - 0.4f));
    drawObject(s, s.floor, floorM, glm::vec3(0.75f, 0.77f, 0.82f), 0.0f,
               s.stoneTex, 1, 5.0f, 0.0f);

    for (int i = 0; i < 4; ++i)
        drawObject(s, s.leg, legMatrix(i), glm::vec3(0.32f, 0.16f, 0.08f), 0.0f,
                   s.woodTex, 1, 2.0f, 0.05f);

    glm::mat4 moonM =
        glm::translate(glm::mat4(1.0f), glm::vec3(24.0f, -12.0f, 38.0f));
    moonM = glm::rotate(moonM, time * 0.05f, glm::vec3(0.0f, 0.0f, 1.0f));
    drawObject(s, s.moon, moonM,
               lights.moon ? glm::vec3(1.0f) : glm::vec3(0.25f),
               lights.moon ? 1.0f : 0.0f, s.moonTex, 1, 1.0f, 0.0f);

    glm::mat4 compass = compassMatrix(time, wall);

    glStencilFunc(GL_ALWAYS, 4, 0xFF);
    glStencilMask(0x04);
    drawObject(s, s.compass, compass, glm::vec3(0.14f, 0.12f, 0.11f),
               lights.compass ? glm::mix(0.45f, 0.0f, wall) : 0.0f, s.woodTex,
               1, 1.0f, 0.02f);
    glStencilMask(0x00);

    const int windTiles[4] = {28, 27, 30, 29};
    const float windAngles[4] = {0.0f, PI * 0.5f, PI, -PI * 0.5f};
    for (int w = 0; w < 4; ++w)
    {
        glm::mat4 wm =
            glm::rotate(compass, windAngles[w], glm::vec3(0.0f, 0.0f, 1.0f));
        wm = glm::translate(wm, glm::vec3(0.0f, -1.15f, 0.125f));
        wm = glm::rotate(wm, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        wm = glm::scale(wm, glm::vec3(0.85f));
        drawObject(s, s.face, wm, glm::vec3(1.0f),
                   lights.compass ? glm::mix(0.95f, 0.10f, wall) : 0.0f,
                   s.tiles[windTiles[w]], 2, 1.0f, 0.04f);
    }

    for (int d = 0; d < 2; ++d)
    {
        glStencilFunc(GL_ALWAYS, 2, 0xFF);
        glStencilMask(0x02);
        drawDie(s, dieMatrix(compass, d, time, wall),
                lights.compass ? glm::mix(0.75f, 0.1f, wall) : 0.0f);
        glStencilMask(0x00);
    }

    for (size_t i = 0; i < s.pieces.size(); ++i)
    {
        const TileInstance &t = s.pieces[i];
        int ref = int(i % 240) + 10;
        glm::mat4 tm = toMatrix(placeTile(t, time, wall));
        drawTile(s, tm, ref);
        drawFace(s, tm, s.tiles[t.face]);
    }
}

void drawShadowCasters(const Scene &s, unsigned int shadowProgram, float time,
                       float wall, bool includeCenter, bool includeLanterns)
{
    int modelLoc = glGetUniformLocation(shadowProgram, "model");
    auto castBox = [&](const glm::mat4 &m, glm::vec3 size)
    {
        glm::mat4 boxM = glm::scale(m, size * 0.5f);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(boxM));
        drawMesh(s.skyboxMesh);
    };

    auto castMesh = [&](const Mesh &mesh, const glm::mat4 &m)
    {
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(m));
        drawMesh(mesh);
    };

    castBox(
        glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, TABLE_Z - 0.5f)),
        glm::vec3(27.0f, 27.0f, 0.8f));

    for (int i = 0; i < 4; ++i)
        castBox(legMatrix(i), glm::vec3(1.3f, 1.3f, LEG_H));

    if (includeLanterns)
    {
        for (int i = 0; i < 4; ++i)
            for (const ModelPart &p : s.lantern.parts)
                castMesh(p.mesh, lanternMatrix(i));
    }

    if (includeCenter)
    {
        glm::mat4 compass = compassMatrix(time, wall);
        castBox(compass, glm::vec3(3.4f, 3.4f, 0.24f));
        for (int d = 0; d < 2; ++d)
            castBox(dieMatrix(compass, d, time, wall),
                    glm::vec3(0.22f, 0.22f, 0.22f));
    }

    const glm::vec3 tileSize(TILE_W, TILE_D, TILE_H);
    for (const TileInstance &t : s.pieces)
        castBox(toMatrix(placeTile(t, time, wall)), tileSize);
}

void deleteScene(Scene &s)
{
    deleteMesh(s.tile);
    deleteMesh(s.back);
    deleteMesh(s.face);
    glDeleteTextures(TILE_TYPE_COUNT, s.tiles);
    glDeleteTextures(1, &s.woodTex);
    glDeleteTextures(1, &s.feltTex);
    glDeleteTextures(1, &s.moonTex);
    glDeleteTextures(1, &s.skyboxTex);
    glDeleteTextures(1, &s.stoneTex);
    glDeleteTextures(1, &s.depthCubemap);
    glDeleteTextures(4, s.cornerDepthCubemap);
    glDeleteTextures(1, &s.dirDepthMap);
    glDeleteTextures(6, s.dieFaces);
    glDeleteFramebuffers(1, &s.depthMapFBO);
    glDeleteFramebuffers(4, s.cornerDepthFBO);
    glDeleteFramebuffers(1, &s.dirDepthFBO);
    deleteModel(s.lantern);
    deleteMesh(s.die);
    deleteMesh(s.table);
    deleteMesh(s.felt);
    deleteMesh(s.compass);
    deleteMesh(s.moon);
    deleteMesh(s.skyboxMesh);
    deleteMesh(s.leg);
    deleteMesh(s.floor);
}
