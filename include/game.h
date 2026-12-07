#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>

const int TILE_TYPE_COUNT = 34;
const int PLANET_COUNT = 8;
const float TILE_W = 0.75f, TILE_D = 0.45f, TILE_H = 1.0f;
const float TABLE_Z = -4.0f;
const float PI = 3.14159265359f;

enum TileRole
{
    ROLE_FREE,
    ROLE_PLANET,
    ROLE_JUPITER,
    ROLE_MOON,
    ROLE_RING,
    ROLE_BELT
};

struct TileInstance
{
    int face;
    TileRole role;
    int slot;
    int parent;
    int seed;
    glm::vec3 tablePos;
    glm::quat tableRot;
    float tableScale;
    float arc;
};

enum Seat
{
    SEAT_SOUTH,
    SEAT_EAST,
    SEAT_NORTH,
    SEAT_WEST
};

float seatAngle(int seat);
glm::vec3 handSlot(int seat, float slot);
TileInstance makePlanetPiece(int planet, int face);

std::vector<TileInstance> dealGame();
