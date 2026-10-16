# Phase 1 — Window, 2D Shapes & Input

## Objective
Start the project and implement the essential functionality: opening a window, clearing the screen, drawing 2D shapes, and receiving input from the mouse and keyboard.

Team size **N = 3**, so there are 3 shapes, one per team member.

## Implemented Features

### 1. Startup and Initialization
Everything is prepared before entering the game loop (`main.cpp`):
- GLFW is initialized and a **1280×720** window titled **"Phase 1"** is created with an **OpenGL 3.3 core** context (forward compatible).
- OpenGL function pointers are loaded with **GLAD**.
- The keyboard callback is registered.
- The **shader program** is compiled and linked from `shaders/main.vert` and `shaders/main.frag` (the app exits cleanly if this fails).
- The **meshes** of all three shapes are created once, each with its own **VAO, VBO and EBO** (`Mesh::create` in `mesh.hpp`).

### 2. Rendering
Every frame:
1. The viewport is set to the framebuffer size (the frame is skipped while the window is minimized).
2. The window is **cleared** to a dark blue-gray (`0.12, 0.12, 0.18`).
3. An **orthographic projection** in window coordinates (`glm::ortho(0, width, 0, height)`) is built, so one unit = one screen coordinate with the origin at the bottom-left.
4. The model matrix translates the shape to the mouse position and scales it to an 80 px radius; `MVP = P * M` is sent to the shader with a white `tint`.
5. The **currently selected shape** is drawn with `glDrawElements(GL_TRIANGLES, ...)`, then buffers are swapped.

### The Shapes
All shapes are built in local space (centered at the origin, radius ≈ 1, y-up) with per-vertex colors, and each lives in its own file.

| Key | Shape | File | Construction |
|---|---|---|---|
| `1` | **5-point star** | `shapes/star.cpp` | Center vertex + 10 rim vertices alternating between radius 1.0 (tips) and 0.4 (inner corners) every 36°, first tip pointing up; drawn as a triangle fan (10 triangles). Orange tips, yellow corners, pale-yellow center → color gradient. |
| `2` | **Heart** | `shapes/heart.cpp` | 64 rim points sampled from the parametric heart curve `x = 16 sin³t`, `y = 13 cos t − 5 cos 2t − 2 cos 3t − cos 4t` (scaled by 1/17), fanned from the origin. Crimson rim fading to a pink center. |
| `3` | **Smiley face** | `shapes/smiley.cpp` | One mesh made of several parts: a yellow face disc (64 segments), two black eye discs, and a black mouth drawn as a thick arc (band between radii 0.5 and 0.62, from 200° to 340°). Parts are appended in back-to-front order so the features draw on top of the face. |

All three are more complex than a quadrilateral, and none is a translated, scaled or rotated copy of another.

### 3. Input Handling
- **ESC** — closes the window and quits the application (`glfwSetWindowShouldClose`).
- **1 / 2 / 3** — switch to the star / heart / smiley. Other keys are ignored.
- **Mouse** — the selected shape follows the cursor. The cursor position (origin top-left, y-down) is read every frame and its y is flipped to match the projection. The projection uses the window size (same space as the cursor) and the viewport uses the framebuffer size, so the shape stays under the cursor after resizing and on high-DPI displays.

## Code Organization
| File | Contents |
|---|---|
| `main.cpp` | Initialization, key callback, game loop, cleanup |
| `mesh.hpp` | `Color`, `Vertex`, `Mesh` (VAO/VBO/EBO creation, drawing, deletion) |
| `shader.hpp` | `Shader` (load, compile and link shaders, uniform lookup) |
| `shapes/shapes.hpp` | Declarations of the three shape-creation functions |
| `shapes/star.cpp` | Star mesh |
| `shapes/heart.cpp` | Heart mesh |
| `shapes/smiley.cpp` | Smiley mesh (with `append_disc` / `append_arc` helpers) |
| `shaders/main.vert` | Transforms positions by `MVP`, passes the vertex color |
| `shaders/main.frag` | Outputs vertex color × `tint` |

## Changes from the Lab 3 Starter Code
- `Mesh` and `Shader` were moved out of `main.cpp` into `mesh.hpp` and `shader.hpp` unchanged.
- The 3D-only code (`Entity`, `Camera`, `World`, `CameraController`, `StandardMaterial`, cube mesh, depth test, back-face culling) was removed.
- `CMakeLists.txt` now compiles the shape files and adds the project root to the include path.

## How to Test
1. Run `make run` (use `make rebuild` first if CMake complains about a different source directory).
2. The star appears under the cursor on a cleared background; move the mouse and it follows.
3. Press `2` → heart, `3` → smiley, `1` → star. Pressing `4` or higher does nothing.
4. Resize the window — the shape stays under the cursor.
5. Press `ESC` — the application exits.
