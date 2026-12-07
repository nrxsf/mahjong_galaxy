cmake_minimum_required(VERSION 3.16)
project(mahjong_galaxy C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(assimp REQUIRED)

add_executable(mahjong_galaxy
    src/main.cpp
    src/mesh.cpp
    src/model.cpp
    src/scene.cpp
    src/texture.cpp
    src/game.cpp
    src/glad.c)

target_include_directories(mahjong_galaxy PRIVATE include)
target_compile_definitions(mahjong_galaxy PRIVATE ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")
target_link_libraries(mahjong_galaxy PRIVATE glfw OpenGL::GL assimp ${CMAKE_DL_LIBS})
