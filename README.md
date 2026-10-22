# Farm Game

A small 3D farming game written in C++17 with OpenGL 3.3. Till the soil, plant seeds, wait, harvest, sell.

## Building

### Windows, Visual Studio 2022

1. In the Visual Studio Installer, make sure **Desktop development with C++** is installed (it includes the CMake tools).
2. Install Git if you do not have it, and make sure you are online: the first configure downloads GLFW and GLM.
3. Open Visual Studio and choose **File > Open > Folder**, then pick this folder.
4. Wait for "CMake generation finished" in the Output window (the first run takes a minute).
5. Choose `farm-game.exe` as the startup item and press **F5**.

### Command line (any platform)

```
cmake -S . -B build
cmake --build build
```

Then run `build/farm-game` (on Windows with Visual Studio generators it is `build/Debug/farm-game.exe`).
For an optimized build add `-DCMAKE_BUILD_TYPE=Release` when configuring. Release builds compile the
OpenGL error checks out (`GLCall`), Debug builds keep them.

On Linux GLFW needs the X11 or Wayland development packages. See the GLFW build guide, or configure with
`-DGLFW_BUILD_WAYLAND=OFF` to build for X11 only.

## Controls

| Input | Action |
|---|---|
| Left click | Use the current tool on the tile under the cursor |
| 1 / 2 / 3 | Hoe / Plant / Harvest |
| C | Next seed |
| W A S D | Pan the camera |
| Q / E | Rotate the camera |
| Z / X or mouse wheel | Zoom |
| Right mouse drag | Orbit |
| Esc | Quit |

The "Farm" panel also has a game speed slider, which is handy for testing slow crops.

## Project layout

```
src/
  main.cpp         window, OpenGL context, ImGui and input (the only file that calls GLFW)
  engine/          thin OpenGL wrappers: Shader, Texture, buffers, Renderer, asset paths
  game/            the game itself
    FarmGrid.h       tiles, crops and their rules (no OpenGL, easy to test)
    FarmCamera.h     orbit camera and mouse picking math
    FarmGame.*       update, drawing and the UI panel
    Input.h          FrameInput: everything the game needs to know about the player each frame
assets/            shaders, models, textures (copied next to the executable after each build)
third_party/       ImGui, stb_image and the generated glad OpenGL loader
tests/             unit tests for the rules and the picking math
CMakeLists.txt     build description, commented step by step
```

The game code never calls GLFW. `main.cpp` reads the keyboard and mouse and fills in a `FrameInput` once
per frame. A different platform layer (for example Android touch input) only has to fill in the same struct.

## Everyday tasks

- **Add a source file:** create it under `src/engine/` or `src/game/` and build. CMake finds it by itself.
- **Add an asset:** drop it into `assets/`. It is copied next to the executable on the next build and loaded
  with `Paths::Asset("shaders/Farm.shader")`.
- **Add a library:** download it with `FetchContent` (see how GLFW is added in `CMakeLists.txt`) or put its
  source under `third_party/`, then add it to `target_link_libraries`.
- **Run the tests:** configure with `-DFARM_BUILD_TESTS=ON`, build, then run `farm-tests` or `ctest` in the build folder.

## Third-party libraries

GLFW (zlib license), GLM (MIT), Dear ImGui (MIT), stb_image (public domain / MIT) and glad (generated
OpenGL loader). Check each project's license before you publish the game.
