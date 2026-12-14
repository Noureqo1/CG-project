# CG Project

A computer graphics course project built with **C++20** and **OpenGL 3.3 (core profile)**, using GLFW for windowing and input, GLAD for loading OpenGL functions, and GLM for math. The project is developed in phases, starting from the Lab 3 code.

## Current Status — Phase 2: Simple Game Engine
A small, general-purpose 3D engine with an **Entity Component System**. The whole scene comes from a JSON file in `config/` and is read at run time, so it can be changed without recompiling:
- assets: shaders, textures, samplers, meshes, materials;
- entities in a scene graph, with their components;
- systems;
- render settings: sky and post-processing.

A forward renderer draws the opaque objects, then the sky, then the transparent objects from far to near, then the post-processing effects.

| Input | Action |
|---|---|
| Hold left mouse + move | Look around |
| `W` `A` `S` `D` | Move forward / left / backward / right |
| `Q` / `E` | Move up / down |
| `Left Shift` | Move faster |
| `ESC` | Quit |

### The game: Shape Hunt
An open-world game built on the engine (`config/game.jsonc`, run with `make play`). Walk around a walled village and collect all 10 Phase 1 shapes before the 90-second timer runs out. Houses, trees and walls are solid.
- **Controls:** `WASD` walk, hold left mouse or use `←`/`→` to turn, `Shift` sprint, `R` restart, `ESC` quit.
- **Progress:** an in-world HUD (item slots and a time bar), plus the window title.

The game's rules live in `game/` and plug into the engine through a registry, so the engine stays general-purpose. See [docs/Game.md](docs/Game.md).

See [docs/Phase2.md](docs/Phase2.md) for the architecture, the scene file format and a discussion Q&A, and [docs/Phase1.md](docs/Phase1.md) for Phase 1 (window, shapes, input). [docs/CatchGame.md](docs/CatchGame.md) documents an earlier 2D exercise, kept in git history only.

## Requirements
- Windows with **Visual Studio 2022** (MSVC, Desktop development with C++)
- **CMake** 3.10 or newer
- **Ninja**
- **GNU Make** (e.g. `scoop install make`)
- A GPU/driver supporting OpenGL 3.3

All other dependencies are in `vendor/`:
- GLFW, GLAD, GLM;
- nlohmann/json (scene files);
- stb_image / stb_image_write (textures, screenshots);
- tinyobjloader (OBJ models).

## Build & Run
All commands are in the [Makefile](Makefile). Each one loads the MSVC environment by itself, so run them from any terminal:

| Command | What it does |
|---|---|
| `make` / `make build` | Configure `build/` with CMake + Ninja (first time only), then build |
| `make run` | Build, then run `build/lab3.exe` with `config/scene.jsonc` |
| `make run CONFIG=config/scene-ortho.jsonc` | Run another scene |
| `make play` | Build, then run the game (`config/game.jsonc`) |
| `make configure` | Re-run CMake to regenerate the build files |
| `make clean` | Delete the `build/` folder |
| `make rebuild` | `clean` then `build` |

If Visual Studio is not installed in the default Community location, pass the path to `vcvars64.bat`:
```bat
make run VCVARS="C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
```
`BUILD_DIR` can be overridden the same way.

Manual build without Make (from an "x64 Native Tools Command Prompt for VS 2022"):
```bat
cmake -B build -G Ninja
cmake --build build
build\lab3.exe -c config/scene.jsonc
```

Command-line options of `lab3.exe`:

| Option | Meaning |
|---|---|
| `-c <file>` | Scene file to load (default `config/scene.jsonc`) |
| `-f <n>` | Quit after `n` frames |
| `-s <file.png>` | With `-f`, save the last frame as a PNG |

> Paths in the scene files are relative to the **project root**, so run the program from there (as `make run` does).
>
> If CMake says the cache was created in a different directory, run `make rebuild`.

## Project Structure
```
CG-project/
├── main.cpp            # Command-line options, reads the scene file, runs the Application
├── engine/
│   ├── application.*   # Window, game loop, scene loading, screenshots
│   ├── input.*         # Keyboard/mouse state
│   ├── asset-loader.*  # AssetLoader<T>: name -> shared asset
│   ├── deserialize-utils.*  # JSON -> glm, OpenGL constant names
│   ├── ecs/            # World, Entity, Component, Transform
│   ├── components/     # Camera, Mesh Renderer, Free Camera Controller, Movement, Collider, Character Controller
│   ├── systems/        # Forward renderer, movement, free camera controller, character controller, collision
│   ├── physics/        # World-space colliders and overlap tests
│   ├── material/       # PipelineState, Material, TintedMaterial, TexturedMaterial
│   ├── mesh/           # Vertex, Mesh, OBJ loader, builtin meshes
│   ├── shader/         # ShaderProgram
│   └── texture/        # Texture2D, Sampler
├── game/               # Shape Hunt: Collectible/HUD components, the collect-game system, register_game_types()
├── shapes/             # Phase 1 shapes (star, heart, smiley), usable as builtin meshes
├── assets/
│   ├── shaders/        # mesh.vert, tinted.frag, textured.frag, fullscreen.vert, postprocess/*.frag
│   ├── textures/       # Generated PNG textures (incl. the sky)
│   └── models/         # Generated OBJ models
├── config/             # Scene files (*.jsonc)
├── tools/
│   └── generate_assets.py   # Regenerates assets/textures and assets/models
├── docs/               # Phase docs and lab handouts
├── vendor/             # Third-party libraries
├── CMakeLists.txt
└── Makefile
```

## Making a Scene
Copy a file from `config/`, edit it, and run it with `make run CONFIG=config/<your-file>.jsonc`. The format is described in [docs/Phase2.md](docs/Phase2.md#scene-file-reference). To regenerate the demo textures and models, run `python -I tools/generate_assets.py`.
