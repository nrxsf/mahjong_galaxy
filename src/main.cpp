#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <string>
#include <cmath>
#include "scene.h"
#include "shaders.h"

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void key_callback(GLFWwindow *window, int key, int scancode, int action,
                  int mods);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
void cursor_callback(GLFWwindow *window, double x, double y);
void processInput(GLFWwindow *window, float dt);

const unsigned int SCR_WIDTH = 1000;
const unsigned int SCR_HEIGHT = 750;

float camRadius = 24.0f;
float angleH = 270.0f;
float angleV = 45.0f;
glm::vec3 camTarget(0.0f);
int followPlanet = -1;
bool isPerspective = true;
bool paused = false;
bool wallMode = true;

LightState lights;

unsigned int createShaderProgram(const char *vertexSrc, const char *fragmentSrc,
                                 const char *geometrySrc = nullptr)
{
    const char *sources[3] = {vertexSrc, fragmentSrc, geometrySrc};
    const GLenum types[3] = {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER,
                             GL_GEOMETRY_SHADER};
    int count = geometrySrc ? 3 : 2;
    unsigned int program = glCreateProgram();
    int ok = 0;
    char log[1024];

    for (int i = 0; i < count; ++i)
    {
        unsigned int shader = glCreateShader(types[i]);
        glShaderSource(shader, 1, &sources[i], NULL);
        glCompileShader(shader);
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            glGetShaderInfoLog(shader, sizeof(log), NULL, log);
            std::cout << "Shader error:\n" << log << std::endl;
        }
        glAttachShader(program, shader);
        glDeleteShader(shader);
    }

    glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        glGetProgramInfoLog(program, sizeof(log), NULL, log);
        std::cout << "Link error:\n" << log << std::endl;
    }

    return program;
}

int main()
{
    if (!glfwInit())
    {
        std::cout << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow *window =
        glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Mahjong Galaxy", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(
        1); // вертикальная синхронизация: не крутим цикл на сотнях FPS
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetCursorPosCallback(window, cursor_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_STENCIL_TEST);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    unsigned int program =
        createShaderProgram(vertexShaderSource, fragmentShaderSource);
    unsigned int skyProgram =
        createShaderProgram(skyboxVertexSource, skyboxFragmentSource);
    unsigned int shadowProgram = createShaderProgram(
        shadowVertexSource, shadowFragmentSource, shadowGeometrySource);
    unsigned int dirShadowProgram =
        createShaderProgram(dirShadowVertexSource, dirShadowFragmentSource);
    unsigned int outlineProgram =
        createShaderProgram(outlineVertexSource, outlineFragmentSource);

    glUseProgram(skyProgram);
    glUniform1i(glGetUniformLocation(skyProgram, "skybox"), 0);

    Scene scene;
    initScene(scene, program);

    int viewLoc = glGetUniformLocation(program, "view");
    int projLoc = glGetUniformLocation(program, "projection");
    int viewPosLoc = glGetUniformLocation(program, "viewPos");
    int farPlaneLoc = glGetUniformLocation(program, "farPlane");
    int lightSpaceLoc = glGetUniformLocation(program, "lightSpaceMatrix");

    std::cout << "Controls:\n"
              << " Mouse drag / A D W S - rotate camera\n"
              << " Wheel / Q E          - zoom\n"
              << " Arrows               - move camera target\n"
              << " 1-8                  - follow planet, 0 - center\n"
              << " Space                - assemble the wall\n"
              << " F                    - pause\n"
              << " P / O                - perspective / orthogonal\n"
              << " Z                    - turn off moon\n"
              << " X                    - turn off compass\n"
              << " C                    - turn off lanters\n";

    float lastFrame = glfwGetTime();
    float orbitTime = 0.0f;
    float wallProgress = 1.0f;

    while (!glfwWindowShouldClose(window))
    {
        float now = glfwGetTime();
        float dt = now - lastFrame;
        lastFrame = now;
        processInput(window, dt);

        if (!paused)
            orbitTime += dt;
        wallProgress =
            glm::clamp(wallProgress + (wallMode ? dt : -dt) * 0.5f, 0.0f, 1.0f);
        float wall = glm::smoothstep(0.0f, 1.0f, wallProgress);

        const float nearPlane = 0.5f;
        const float farPlane = 60.0f;
        glm::vec3 lightPos = getCenterLightPos(wall);
        glm::mat4 shadowProj =
            glm::perspective(glm::radians(90.0f), 1.0f, nearPlane, farPlane);
        glm::mat4 shadowTransforms[6] = {
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(1, 0, 0),
                                     glm::vec3(0, -1, 0)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(-1, 0, 0),
                                     glm::vec3(0, -1, 0)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0, 1, 0),
                                     glm::vec3(0, 0, 1)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0, -1, 0),
                                     glm::vec3(0, 0, -1)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0, 0, 1),
                                     glm::vec3(0, -1, 0)),
            shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0, 0, -1),
                                     glm::vec3(0, -1, 0))};

        glViewport(0, 0, 2048, 2048);
        glBindFramebuffer(GL_FRAMEBUFFER, scene.depthMapFBO);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(shadowProgram);
        for (int i = 0; i < 6; ++i)
        {
            std::string name = "shadowMatrices[" + std::to_string(i) + "]";
            glUniformMatrix4fv(
                glGetUniformLocation(shadowProgram, name.c_str()), 1, GL_FALSE,
                glm::value_ptr(shadowTransforms[i]));
        }
        glUniform1f(glGetUniformLocation(shadowProgram, "farPlane"), farPlane);
        glUniform3fv(glGetUniformLocation(shadowProgram, "lightPos"), 1,
                     glm::value_ptr(lightPos));
        drawShadowCasters(scene, shadowProgram, orbitTime, wall, false, true);

        const glm::vec2 corners[4] = {
            {-11.2f, -11.2f}, {11.2f, -11.2f}, {11.2f, 11.2f}, {-11.2f, 11.2f}};
        glViewport(0, 0, 2048, 2048);
        for (int c = 0; c < 4; ++c)
        {
            glm::vec3 cPos(corners[c].x, corners[c].y, TABLE_Z + 1.25f);
            glm::mat4 cTransforms[6] = {
                shadowProj * glm::lookAt(cPos, cPos + glm::vec3(1, 0, 0),
                                         glm::vec3(0, -1, 0)),
                shadowProj * glm::lookAt(cPos, cPos + glm::vec3(-1, 0, 0),
                                         glm::vec3(0, -1, 0)),
                shadowProj * glm::lookAt(cPos, cPos + glm::vec3(0, 1, 0),
                                         glm::vec3(0, 0, 1)),
                shadowProj * glm::lookAt(cPos, cPos + glm::vec3(0, -1, 0),
                                         glm::vec3(0, 0, -1)),
                shadowProj * glm::lookAt(cPos, cPos + glm::vec3(0, 0, 1),
                                         glm::vec3(0, -1, 0)),
                shadowProj * glm::lookAt(cPos, cPos + glm::vec3(0, 0, -1),
                                         glm::vec3(0, -1, 0))};

            glBindFramebuffer(GL_FRAMEBUFFER, scene.cornerDepthFBO[c]);
            glClear(GL_DEPTH_BUFFER_BIT);
            for (int i = 0; i < 6; ++i)
            {
                std::string name = "shadowMatrices[" + std::to_string(i) + "]";
                glUniformMatrix4fv(
                    glGetUniformLocation(shadowProgram, name.c_str()), 1,
                    GL_FALSE, glm::value_ptr(cTransforms[i]));
            }
            glUniform3fv(glGetUniformLocation(shadowProgram, "lightPos"), 1,
                         glm::value_ptr(cPos));
            drawShadowCasters(scene, shadowProgram, orbitTime, wall, true,
                              false);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        glm::vec3 moonDir = glm::normalize(glm::vec3(-0.4f, 0.3f, -1.0f));
        glm::mat4 lightProj =
            glm::ortho(-24.0f, 24.0f, -24.0f, 24.0f, 1.0f, 80.0f);
        glm::mat4 lightView = glm::lookAt(-moonDir * 35.0f, glm::vec3(0.0f),
                                          glm::vec3(0.0f, 0.0f, 1.0f));
        glm::mat4 lightSpaceMatrix = lightProj * lightView;

        glViewport(0, 0, 4096, 4096);
        glBindFramebuffer(GL_FRAMEBUFFER, scene.dirDepthFBO);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(dirShadowProgram);
        glUniformMatrix4fv(
            glGetUniformLocation(dirShadowProgram, "lightSpaceMatrix"), 1,
            GL_FALSE, glm::value_ptr(lightSpaceMatrix));
        drawShadowCasters(scene, dirShadowProgram, orbitTime, wall, true, true);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (height == 0)
            height = 1;
        glViewport(0, 0, width, height);
        glStencilMask(0xFF);
        glClearColor(0.03f, 0.04f, 0.09f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT |
                GL_STENCIL_BUFFER_BIT);

        float aspect = (float)width / (float)height;
        glm::mat4 perspectiveProj = glm::frustum(
            -0.25f * aspect, 0.25f * aspect, -0.25f, 0.25f, 0.5f, 200.0f);
        glm::mat4 projection;
        if (isPerspective)
        {
            projection = perspectiveProj;
        }
        else
        {
            float size = camRadius * 0.5f;
            projection = glm::ortho(-size * aspect, size * aspect, -size, size,
                                    0.1f, 200.0f);
        }

        glm::vec3 target = camTarget;
        if (followPlanet >= 0)
            target = planetPosition(followPlanet, orbitTime, wall);

        float radH = glm::radians(angleH);
        float radV = glm::radians(angleV);
        glm::vec3 offset(std::cos(radV) * std::cos(radH),
                         std::cos(radV) * std::sin(radH), std::sin(radV));
        glm::vec3 camUp(-std::sin(radV) * std::cos(radH),
                        -std::sin(radV) * std::sin(radH), std::cos(radV));
        glm::vec3 camPos = target + camRadius * offset;
        glm::mat4 view = glm::lookAt(camPos, target, camUp);

        glUseProgram(program);
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniform3fv(viewPosLoc, 1, glm::value_ptr(camPos));
        glUniform1f(farPlaneLoc, farPlane);
        glUniformMatrix4fv(lightSpaceLoc, 1, GL_FALSE,
                           glm::value_ptr(lightSpaceMatrix));

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_CUBE_MAP, scene.depthCubemap);
        for (int c = 0; c < 4; ++c)
        {
            glActiveTexture(GL_TEXTURE2 + c);
            glBindTexture(GL_TEXTURE_CUBE_MAP, scene.cornerDepthCubemap[c]);
        }
        glActiveTexture(GL_TEXTURE6);
        glBindTexture(GL_TEXTURE_2D, scene.dirDepthMap);
        glActiveTexture(GL_TEXTURE0);

        drawScene(scene, orbitTime, wall, lights);
        drawSkybox(scene, skyProgram, view, perspectiveProj);

        if (wall < 0.99f)
        {
            glUseProgram(outlineProgram);
            glUniformMatrix4fv(
                glGetUniformLocation(outlineProgram, "projection"), 1, GL_FALSE,
                glm::value_ptr(projection));
            glUniformMatrix4fv(glGetUniformLocation(outlineProgram, "view"), 1,
                               GL_FALSE, glm::value_ptr(view));
            glUniform2f(glGetUniformLocation(outlineProgram, "viewportSize"),
                        (float)width, (float)height);
            drawTileOutlines(scene, outlineProgram, orbitTime, wall);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    deleteScene(scene);
    glDeleteProgram(program);
    glDeleteProgram(skyProgram);
    glDeleteProgram(shadowProgram);
    glDeleteProgram(dirShadowProgram);
    glDeleteProgram(outlineProgram);
    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window, float dt)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    auto down = [&](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
    const float rotSpeed = 70.0f * dt;
    if (down(GLFW_KEY_A))
        angleH -= rotSpeed;
    if (down(GLFW_KEY_D))
        angleH += rotSpeed;
    if (down(GLFW_KEY_W))
        angleV += rotSpeed;
    if (down(GLFW_KEY_S))
        angleV -= rotSpeed;
    if (down(GLFW_KEY_Q))
        camRadius -= 10.0f * dt;
    if (down(GLFW_KEY_E))
        camRadius += 10.0f * dt;

    float radH = glm::radians(angleH);
    glm::vec3 forward(-std::cos(radH), -std::sin(radH), 0.0f);
    glm::vec3 right(-std::sin(radH), std::cos(radH), 0.0f);
    glm::vec3 move(0.0f);
    if (down(GLFW_KEY_UP))
        move += forward;
    if (down(GLFW_KEY_DOWN))
        move -= forward;
    if (down(GLFW_KEY_RIGHT))
        move += right;
    if (down(GLFW_KEY_LEFT))
        move -= right;
    camTarget += move * 7.0f * dt;

    camRadius = glm::clamp(camRadius, 3.0f, 45.0f);
}

void key_callback(GLFWwindow *window, int key, int scancode, int action,
                  int mods)
{
    if (action != GLFW_PRESS)
        return;

    switch (key)
    {
    case GLFW_KEY_P:
        isPerspective = true;
        break;
    case GLFW_KEY_O:
        isPerspective = false;
        break;
    case GLFW_KEY_F:
        paused = !paused;
        break;
    case GLFW_KEY_SPACE:
        wallMode = !wallMode;
        break;
    case GLFW_KEY_Z:
        lights.moon = !lights.moon;
        break;
    case GLFW_KEY_X:
        lights.compass = !lights.compass;
        break;
    case GLFW_KEY_C:
        lights.lanterns = !lights.lanterns;
        break;
    case GLFW_KEY_1:
    case GLFW_KEY_2:
    case GLFW_KEY_3:
    case GLFW_KEY_4:
    case GLFW_KEY_5:
    case GLFW_KEY_6:
    case GLFW_KEY_7:
    case GLFW_KEY_8:
        followPlanet = key - GLFW_KEY_1;
        camRadius = 6.0f;
        break;
    case GLFW_KEY_0:
        followPlanet = -1;
        camTarget = glm::vec3(0.0f);
        camRadius = 22.0f;
        break;
    default:
        break;
    }
}

void cursor_callback(GLFWwindow *window, double x, double y)
{
    static double lastX = x, lastY = y;
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        float dirH = (std::cos(glm::radians(angleV)) >= 0.0f) ? 1.0f : -1.0f;
        angleH -= (float)(x - lastX) * 0.3f * dirH;
        angleV += (float)(y - lastY) * 0.3f;
    }
    lastX = x;
    lastY = y;
}

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset)
{
    camRadius -= (float)yoffset * 1.2f;
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);
}
