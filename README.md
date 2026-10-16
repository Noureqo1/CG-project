# CG Project

A computer graphics course project built with **C++20** and **OpenGL 3.3 (core profile)**, using GLFW for windowing and input, GLAD for loading OpenGL functions, and GLM for math. The project is developed in phases, starting from the Lab 3 code.

## Current Status — Phase 1
A 2D scene where one of the team's three shapes follows the mouse:

| Key | Shape |
|---|---|
| `1` | 5-point star |
| `2` | Heart |
| `3` | Smiley face |
| `ESC` | Quit |

See [docs/Phase1.md](docs/Phase1.md) for full details.

## Requirements
- Windows with **Visual Studio 2022** (MSVC, Desktop development with C++)
- **CMake** 3.10 or newer
- **Ninja**
- **GNU Make** (e.g. `scoop install make`)
- A GPU/driver supporting OpenGL 3.3

All other dependencies are in `vendor/` (GLFW, GLAD, GLM).

## Build & Run
All commands are in the [Makefile](Makefile). Each one loads the MSVC environment by itself, so run them from any terminal:

| Command | What it does |
|---|---|
| `make` / `make build` | Configure `build/` with CMake + Ninja (first time only), then build |
| `make run` | Build, then launch `build/lab3.exe` |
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
cd build
lab3.exe
```

> The program loads shaders from `../shaders/`, so it must be run from inside `build/`.
>
> If CMake says the cache was created in a different directory, run `make rebuild`.

## Project Structure
```
CG-project/
├── main.cpp            # Initialization, input handling, game loop
├── mesh.hpp            # Vertex format and Mesh (VAO/VBO/EBO)
├── shader.hpp          # Shader program loading
├── shapes/
│   ├── shapes.hpp      # Shape-creation function declarations
│   ├── star.cpp        # Star
│   ├── heart.cpp       # Heart
│   └── smiley.cpp      # Smiley face
├── shaders/
│   ├── main.vert       # Vertex shader (MVP transform)
│   └── main.frag       # Fragment shader (vertex color × tint)
├── docs/
│   ├── Phase1.md       # Phase 1 features
│   └── labs/           # Lab handouts used as reference
├── vendor/             # GLFW, GLAD, GLM
├── CMakeLists.txt
└── Makefile            # build / run / clean commands
```

## Adding a Shape
1. Create `shapes/<name>.cpp` with a `Mesh create_<name>_mesh()` function (shape centered at the origin, radius ≈ 1).
2. Declare it in `shapes/shapes.hpp`.
3. Add the file to `add_executable` in `CMakeLists.txt`.
4. Increase `SHAPE_COUNT` in `main.cpp` and add the mesh to the `shapes` array.
