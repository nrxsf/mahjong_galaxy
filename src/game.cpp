#include "game.h"
#include <algorithm>
#include <iostream>
#include <random>

constexpr int man(int n) { return n - 1; }
constexpr int pin(int n) { return 8 + n; }
constexpr int sou(int n) { return 17 + n; }
constexpr int EAST_W = 27, SOUTH_W = 28, WEST_W = 29, NORTH_W = 30;
constexpr int HAKU = 31, HATSU = 32, CHUN = 33;

static const int JUPITER_HAND[14] = {man(1), man(9), pin(1),  pin(9), sou(1),
                                     sou(9), EAST_W, SOUTH_W, WEST_W, NORTH_W,
                                     HAKU,   HATSU,  CHUN,    CHUN};

static const int SEAT_HANDS[3][13] = {
    {man(2), man(3), man(4), pin(2), pin(3), pin(4), sou(2), sou(3), sou(4),
     sou(5), sou(6), sou(7), EAST_W},
    {man(1), man(2), man(3), man(4), man(5), man(6), man(7), man(8), man(9),
     HAKU, HAKU, HAKU, HATSU},
    {pin(1), pin(1), pin(3), pin(4), pin(5), pin(6), pin(7), pin(8), sou(3),
     sou(4), sou(5), SOUTH_W, SOUTH_W}};

const unsigned int DEAL_SEED = 2026;
const float ROW_STEP = 0.78f;
const float WALL_DIST = 6.4f;

static glm::vec3 rotZ(glm::vec3 v, float rad)
{
    float c = std::cos(rad), s = std::sin(rad);
    return glm::vec3(v.x * c - v.y * s, v.x * s + v.y * c, v.z);
}

float seatAngle(int seat)
{
    const float angles[4] = {0.0f, PI * 0.5f, PI, -PI * 0.5f};
    return angles[seat];
}

glm::vec3 handSlot(int seat, float slot)
{
    glm::vec3 local((slot - 6.0f) * ROW_STEP, -9.5f, TABLE_Z + TILE_H * 0.5f);
    return rotZ(local, seatAngle(seat));
}

static glm::quat turnZ(float rad)
{
    return glm::angleAxis(rad, glm::vec3(0.0f, 0.0f, 1.0f));
}

static glm::quat faceUp()
{
    return glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
}

static glm::quat faceDown()
{
    return glm::angleAxis(glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
}

static TileInstance piece(int face, glm::vec3 pos, glm::quat rot, float scale,
                          float arc, TileRole role = ROLE_FREE, int slot = 0)
{
    TileInstance t;
    t.face = face;
    t.role = role;
    t.slot = slot;
    t.parent = 0;
    t.seed = 0;
    t.tablePos = pos;
    t.tableRot = rot;
    t.tableScale = scale;
    t.arc = arc;
    return t;
}

TileInstance makePlanetPiece(int planet, int face)
{
    return piece(face, handSlot(SEAT_NORTH, (float)planet),
                 turnZ(seatAngle(SEAT_NORTH)), 1.0f, 1.5f + 0.2f * planet,
                 ROLE_PLANET, planet);
}

std::vector<TileInstance> dealGame()
{
    std::vector<int> deck;
    for (int f = 0; f < TILE_TYPE_COUNT; ++f)
        deck.insert(deck.end(), 4, f);

    auto take = [&](int face)
    {
        auto it = std::find(deck.begin(), deck.end(), face);
        if (it == deck.end())
        {
            std::cout << "Deal error: no more copies of tile " << face
                      << std::endl;
            return;
        }
        deck.erase(it);
    };

    for (int f : JUPITER_HAND)
        take(f);
    for (const auto &hand : SEAT_HANDS)
        for (int f : hand)
            take(f);
    const int doraIndicator = man(4);
    take(doraIndicator);

    std::mt19937 rng(DEAL_SEED);
    std::shuffle(deck.begin(), deck.end(), rng);
    auto draw = [&]()
    {
        if (deck.empty())
        {
            std::cout << "Deal error: deck is empty" << std::endl;
            return 0;
        }
        int f = deck.back();
        deck.pop_back();
        return f;
    };

    std::vector<TileInstance> tiles;
    const glm::vec3 up(0.0f, 0.0f, 1.0f);

    for (int i = 0; i < PLANET_COUNT; ++i)
        tiles.push_back(makePlanetPiece(i, SEAT_HANDS[1][i]));

    for (int k = 0; k < 14; ++k)
        tiles.push_back(piece(JUPITER_HAND[k], handSlot(SEAT_SOUTH, k - 0.5f),
                              turnZ(seatAngle(SEAT_SOUTH)), 1.0f, 1.8f,
                              ROLE_JUPITER, k));

    const int handSeats[3] = {SEAT_EAST, SEAT_NORTH, SEAT_WEST};
    for (int h = 0; h < 3; ++h)
    {
        int first = (h == 1) ? PLANET_COUNT : 0;
        for (int k = first; k < 13; ++k)
            tiles.push_back(piece(SEAT_HANDS[h][k],
                                  handSlot(handSeats[h], (float)k),
                                  turnZ(seatAngle(handSeats[h])), 1.0f, 2.2f));
    }

    for (int seat = 0; seat < 4; ++seat)
    {
        for (int k = 0; k < 12; ++k)
        {
            int row = k / 6, col = k % 6;
            glm::vec3 local((col - 2.5f) * ROW_STEP, -3.2f - row * 1.05f,
                            TABLE_Z + TILE_D * 0.5f);
            tiles.push_back(piece(draw(), rotZ(local, seatAngle(seat)),
                                  turnZ(seatAngle(seat)) * faceUp(), 0.95f,
                                  1.8f));
        }
    }

    for (int k = 0; k < 14; ++k)
    {
        int stack = k / 2, level = k % 2;
        bool dora = (stack == 2 && level == 1);
        glm::vec3 pos((stack - 3.0f) * ROW_STEP, WALL_DIST,
                      TABLE_Z + TILE_D * (0.5f + level));
        tiles.push_back(piece(dora ? doraIndicator : draw(), pos,
                              dora ? faceUp() : faceDown(), 1.0f, 2.5f));
    }

    for (int k = 0; k < 21; ++k)
    {
        int stack = k / 2, level = k % 2;
        float z = TABLE_Z + TILE_D * (0.5f + level);
        if (stack < 5)
        {
            glm::vec3 pos((7 + stack - 3.0f) * ROW_STEP, WALL_DIST, z);
            tiles.push_back(piece(draw(), pos, faceDown(), 1.0f, 2.5f));
        }
        else
        {
            glm::vec3 pos(WALL_DIST, 5.5f - ROW_STEP * (stack - 5), z);
            tiles.push_back(
                piece(draw(), pos, turnZ(PI * 0.5f) * faceDown(), 1.0f, 2.5f));
        }
    }

    if (!deck.empty())
        std::cout << "Deal error: " << deck.size() << " tiles left in the deck"
                  << std::endl;
    return tiles;
}
