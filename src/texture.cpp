#include <glad/glad.h>
#include <glm/glm.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "texture.h"
#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include <cstdint>

unsigned int loadTexture(const char *path, bool repeat)
{
    std::string full = std::string(ASSET_DIR) + "/" + path;
    stbi_set_flip_vertically_on_load(true);
    int width, height, channels;
    unsigned char *data =
        stbi_load(full.c_str(), &width, &height, &channels, 4);
    if (!data)
    {
        std::cout << "Texture not found: " << full << std::endl;
        return 0;
    }
    unsigned int id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);
    return id;
}

static uint32_t hash3(int x, int y, int z)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u +
                 (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

unsigned int loadEquirectangularCubemap(const char *path)
{
    const int N = 1024;
    const float PI = 3.14159265359f;

    int w = 0, h = 0, ch = 0;
    std::string full = std::string(ASSET_DIR) + "/" + path;
    stbi_set_flip_vertically_on_load(false);
    unsigned char *img = stbi_load(full.c_str(), &w, &h, &ch, 3);
    if (!img)
    {
        std::cout << "Failed to load cubemap source: " << full << std::endl;
        return 0;
    }

    unsigned int texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texID);

    std::vector<unsigned char> face(N * N * 3);

    for (int f = 0; f < 6; ++f)
    {
        for (int y = 0; y < N; ++y)
        {
            for (int x = 0; x < N; ++x)
            {
                float u = (2.0f * (x + 0.5f) / N) - 1.0f;
                float v = (2.0f * (y + 0.5f) / N) - 1.0f;
                float dx = 0, dy = 0, dz = 0;
                switch (f)
                {
                case 0:
                    dx = 1;
                    dy = -v;
                    dz = -u;
                    break; // +X
                case 1:
                    dx = -1;
                    dy = -v;
                    dz = u;
                    break; // -X
                case 2:
                    dx = u;
                    dy = 1;
                    dz = v;
                    break; // +Y
                case 3:
                    dx = u;
                    dy = -1;
                    dz = -v;
                    break; // -Y
                case 4:
                    dx = u;
                    dy = -v;
                    dz = 1;
                    break; // +Z
                case 5:
                    dx = -u;
                    dy = -v;
                    dz = -1;
                    break; // -Z
                }

                float len = std::sqrt(dx * dx + dy * dy + dz * dz);
                dx /= len;
                dy /= len;
                dz /= len;

                float lon = std::atan2(dy, dx); // [-PI, PI]
                float lat =
                    std::asin(glm::clamp(dz, -1.0f, 1.0f)); // [-PI/2, PI/2]

                float texU = lon / (2.0f * PI) + 0.5f;
                float texV = 0.5f - lat / PI;

                int px = ((int)(texU * w) % w + w) % w;
                int py = glm::clamp((int)(texV * h), 0, h - 1);

                int srcIdx = (py * w + px) * 3;
                int dstIdx = (y * N + x) * 3;
                for (int c = 0; c < 3; ++c)
                {
                    float val = (img[srcIdx + c] / 255.0f);
                    val = std::pow(val, 1.35f) * 0.78f;
                    face[dstIdx + c] =
                        (unsigned char)(glm::clamp(val, 0.0f, 1.0f) * 255.0f);
                }
            }
        }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGB, N, N, 0,
                     GL_RGB, GL_UNSIGNED_BYTE, face.data());
    }

    stbi_image_free(img);

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return texID;
}
