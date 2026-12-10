<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/517a4409-4ec1-4479-9e26-d09ce7fde6f0" /># Mahjong Galaxy

An interactive 3D OpenGL (3.3 Core) scene written in C++17 that morphs a Riichi Mahjong table into an orbiting planetary system made of mahjong tiles.

## Features

- **Table ↔ Galaxy Morphing**: Smoothly transitions 136 mahjong tiles (all 34 Riichi tile types) between a 4-player dealt table layout (hands, walls, dora indicator, dice) and an 8-planet solar system complete with moons, Jupiter's cluster, Saturn's ring, and an asteroid belt.
- **Lighting & Shadows**: Directional moonlight (`4096×4096` PCF shadow map) and 5 point lights—the central compass and 4 corner glTF lanterns—each with `2048×2048` omnidirectional cubemap shadows. Each light group can be toggled independently.
- **Rendering Details**: Space skybox, Assimp-loaded lantern models, procedurally generated dice pip textures, 4× MSAA, and stencil-based tile outlines while orbiting.
- **Camera Modes**: Free orbit/pan/zoom, perspective and orthographic projection switching, and per-planet tracking.

## Dependencies

System libraries (discovered via CMake):
- CMake ≥ 3.16 and a C++17 compiler
- OpenGL 3.3+
- GLFW3
- Assimp

Bundled in the repository:
- GLAD (`src/glad.c`, `include/glad/`)
- GLM (`include/glm/`)
- `stb_image.h` (`include/stb_image.h`)

## Build & Run

```bash
cmake -B build
cmake --build build
./build/mahjong_galaxy
```

> Note: Asset paths are resolved at compile time via `ASSET_DIR` pointing to `assets/`.

## Controls

| Input | Action |
| --- | --- |
| Left-drag / `W` `A` `S` `D` | Rotate camera |
| Scroll wheel / `Q` `E` | Zoom in / out |
| Arrow keys | Pan camera target |
| `1`–`8` | Follow planet 1–8 |
| `0` | Reset camera to center |
| `Space` | Toggle between table wall and orbiting galaxy |
| `F` | Pause / resume orbital motion |
| `P` / `O` | Switch to perspective / orthographic projection |
| `Z` / `X` / `C` | Toggle moon / compass / lantern lights |
| `Esc` | Quit |

## Project Layout

- `CMakeLists.txt` — CMake build configuration for `mahjong_galaxy`
- `src/` — Application entry point (`main.cpp`), scene & orbit rendering (`scene.cpp`), mahjong deal/layout (`game.cpp`), meshes, textures, and Assimp model loader (`mesh.cpp`, `texture.cpp`, `model.cpp`)
- `include/` — Project headers, inline GLSL shaders (`shaders.h`), and vendored dependencies
- `assets/` — Surface textures (`textures/`), public-domain mahjong tile faces (`tiles/`), and the glTF lantern model (`models/lantern/`)

## Screenshots

<img width="1280" height="535" alt="image" src="https://github.com/user-attachments/assets/5a25a36b-4a5f-455b-aeb8-29e3f75752e2" />

<img width="1280" height="608" alt="image" src="https://github.com/user-attachments/assets/cf81e12d-263f-4d69-83ac-6c380e2d94c0" />


