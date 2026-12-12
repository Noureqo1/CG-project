# Catch the Shapes (2D Mini-Game)

> **Archived.** This was a 2D exercise built on Phase 1, before the course's real Phase 2 (the 3D game engine, see [Phase2.md](Phase2.md)). The engine replaced this code in `main.cpp`; the game itself is kept in git history (commit `efbd307`). The basket mesh (`shapes/basket.cpp`) was removed with it. The file names below refer to that commit.

## Objective
Extend Phase 1 into a small 2D game: a **basket** at the bottom of the window follows the mouse and catches **shapes that fall from the top**. Everything uses what was covered in Lab 2 (buffers, VAOs, shaders) and Lab 3 (uniforms, matrices, the game loop).

Instead of plain squares, the falling objects are the **team's Phase 1 shapes** (star, heart, smiley). Each new object picks one of the three at random. The spec says *"Your colors and sizes may differ"*; the rules are the same as with squares.

## Rules
1. A basket (rectangle) sits at the bottom. It follows the mouse on the **x-axis only** and never leaves the window.
2. Every **1 second**, a new shape appears at a **random x** at the top of the window.
3. Every shape falls straight down at a **constant speed**.
4. When a shape touches the basket, it disappears, the score goes up by 1, and `Score: N` is printed to the console.
5. When a shape fully leaves the window from the bottom, `Game Over! Final score: N` is printed and the program quits.

## Controls
| Input | Action |
|---|---|
| Mouse (x) | Move the basket |
| `ESC` | Quit |

The Phase 1 keys `1`/`2`/`3` (select a shape) were removed, since all shapes are now used at once.

## Constants (`main.cpp`)
| Constant | Value | Meaning |
|---|---|---|
| `WINDOW_W`, `WINDOW_H` | 1280, 720 | Initial window size |
| `SHAPE_COUNT` | 3 | Number of falling shape types (star, heart, smiley) |
| `BASKET_HALF_W` | 100 px | Half the basket's width (basket is 200 px wide) |
| `BASKET_HALF_H` | 15 px | Half the basket's height (basket is 30 px tall) |
| `BASKET_Y` | 40 px | y of the basket's center (never changes) |
| `FALL_SIZE` | 40 px | Radius of a falling shape (each is 80×80 px) |
| `FALL_SPEED` | 200 px/s | Falling speed |
| `SPAWN_INTERVAL` | 1 s | Time between two spawns |

All positions are in **window coordinates**: origin at the bottom-left, x to the right, y up, 1 unit = 1 screen coordinate (pixel on normal displays).

## Files Changed
| File | Change |
|---|---|
| `shapes/basket.cpp` | **New.** `create_basket_mesh()`: a rectangle from (-1,-1) to (1,1), 4 vertices + 6 indices (2 triangles), orange. |
| `shapes/shapes.hpp` | Declares `create_basket_mesh()`. |
| `CMakeLists.txt` | Compiles `shapes/basket.cpp`. |
| `main.cpp` | Game constants, `FallingShape` struct, game state, delta time, basket, spawning, falling, catching, game over, drawing. |

The shaders, `mesh.hpp`, `shader.hpp` and the three Phase 1 shapes were **not changed**. No new uniforms were needed: everything is done with the existing `MVP` matrix and `tint` color.

---

## Implementation, Task by Task

### The game state
```cpp
struct FallingShape {
    glm::vec2 position; // center of the shape in window coordinates
    int shape;          // index into the shapes[] mesh array
};

std::vector<FallingShape> falling; // no fixed limit
int score = 0;
float spawn_timer = 0.0f;          // seconds since last spawn
std::mt19937 rng(std::random_device{}());
double last_time = glfwGetTime();
```
A falling shape is just **data on the CPU**: a position and which mesh to use. The meshes (VAO/VBO/EBO) are created **once** at startup; every falling star reuses the same star mesh with a different model matrix.

### Delta time (used by Tasks 2 and 3)
At the start of every frame:
```cpp
double current_time = glfwGetTime();
float delta_time = (float)(current_time - last_time);
last_time = current_time;
```
`delta_time` is the real time (in seconds) the previous frame took. It is computed **before** the "window is minimized → `continue`" check, so while minimized, `last_time` keeps up and the game is effectively paused instead of jumping forward when restored.

### Task 1 — Basket
```cpp
double mouse_x, mouse_y;
glfwGetCursorPos(window, &mouse_x, &mouse_y);
float basket_x = glm::clamp((float)mouse_x, BASKET_HALF_W, window_width - BASKET_HALF_W);
glm::vec2 basket_position = glm::vec2(basket_x, BASKET_Y);
```
- **x follows the mouse** every frame (`glfwGetCursorPos` is read every frame).
- **y never changes**: it is the constant `BASKET_Y`. `mouse_y` is ignored, so no y-flip is needed here.
- **Stays inside the window**: the basket's left edge is `x - BASKET_HALF_W` and its right edge is `x + BASKET_HALF_W`. For both to be inside `[0, window_width]`, the center must be in `[BASKET_HALF_W, window_width - BASKET_HALF_W]`, which is exactly what `glm::clamp` enforces. When the mouse is outside the window, `glfwGetCursorPos` returns values < 0 or > width, and the clamp still keeps the basket at the edge.
- `glfwSetWindowSizeLimits(window, 400, 300, ...)` stops the window from becoming narrower than the basket, so the clamp range is never empty (min ≤ max).

Drawing: the basket mesh is a 2×2 rectangle centered at the origin, so
```cpp
M = translate(basket_position) * scale(vec3(BASKET_HALF_W, BASKET_HALF_H, 1));
```
turns it into a 200×30 rectangle centered at the basket position.

### Task 2 — Spawning
```cpp
spawn_timer += delta_time;
while(spawn_timer >= SPAWN_INTERVAL) {
    spawn_timer -= SPAWN_INTERVAL;
    std::uniform_real_distribution<float> random_x(FALL_SIZE, window_width - FALL_SIZE);
    falling.push_back({ glm::vec2(random_x(rng), window_height - FALL_SIZE), random_shape(rng) });
}
```
- **Exactly one per second**: the timer accumulates real time. When it passes 1 s, one shape is spawned and 1 s is **subtracted**. Subtracting (not `= 0`) keeps the leftover fraction, so spawns don't drift late. E.g. at 60 FPS the timer reaches 1.0083 s; with `= 0` the extra 0.0083 s would be lost every spawn.
- `while` instead of `if`: if one frame were longer than 1 s (e.g. the window was dragged), all the spawns that should have happened are still made.
- **Random x, fully inside**: the shape's center is chosen in `[FALL_SIZE, window_width - FALL_SIZE]`, so its left and right edges (`x ± FALL_SIZE`) are inside the window.
- **At the top**: `y = window_height - FALL_SIZE` puts the shape's top edge exactly at the top of the window.
- **Random shape**: `random_shape(rng)` picks 0, 1 or 2 → star, heart or smiley.
- **Container**: `std::vector<FallingShape>` grows with `push_back`, so there is no fixed limit.
- The random generator `std::mt19937` is seeded from `std::random_device`, so each run is different.

### Task 3 — Falling
```cpp
it->position.y -= FALL_SPEED * delta_time;
```
`FALL_SPEED` is in **pixels per second**; multiplying by seconds gives the distance to move this frame. Over one second the sum of all `delta_time`s is 1, so every shape moves 200 px per second **regardless of the frame rate**.

### Task 4 — Catching
```cpp
glm::vec2 distance = glm::abs(it->position - basket_position);
if(distance.x < FALL_SIZE + BASKET_HALF_W && distance.y < FALL_SIZE + BASKET_HALF_H) {
    score++;
    printf("Score: %d\n", score);
    it = falling.erase(it);
    continue;
}
```
- **Overlap test (AABB):** both objects are treated as axis-aligned boxes described by a center and half-sizes. Two boxes overlap **if and only if they overlap on the x-axis AND on the y-axis**. On one axis, two intervals overlap when the distance between their centers is less than the sum of their half-sizes:
  ```
  x-axis:   |----shape----|
                   |<-d->|
                         |-----------basket-----------|
  overlap ⇔ |cx_shape − cx_basket| < half_w_shape + half_w_basket
  ```
  Same for y. If either axis fails, there is a gap between the boxes on that axis and they cannot touch.
- **Printed once:** the shape is erased in the same frame it is caught, so on the next frame it no longer exists and cannot be counted again.
- **Erasing while iterating:** `vector::erase` invalidates the iterator, but returns an iterator to the next element. So we write `it = falling.erase(it)` and `continue` (without `++it`), otherwise we would skip an element or use an invalid iterator.
- The falling shapes are not perfect squares (star, heart, smiley), so their **bounding box** `±FALL_SIZE` is used. Every shape has a radius of about 1 in local space, so the box from (-1,-1) to (1,1) scaled by `FALL_SIZE` contains it. This is a standard approximation: a catch may register when a star's empty corner touches the basket.

### Task 5 — Game over
```cpp
if(it->position.y + FALL_SIZE < 0.0f) {
    printf("Game Over! Final score: %d\n", score);
    glfwSetWindowShouldClose(window, GLFW_TRUE);
    break;
}
```
- `position.y + FALL_SIZE` is the shape's **top edge**. Once it is below `y = 0` (the bottom of the window), the shape has **fully** left the window.
- `glfwSetWindowShouldClose` makes `while(!glfwWindowShouldClose(window))` false, so the loop ends **normally**, and the clean-up code after the loop runs: all meshes (including the basket) and the shader are destroyed, then `glfwDestroyWindow` and `glfwTerminate`. We do **not** call `exit()`, which would skip that clean-up.
- `break` stops checking other shapes, so the game-over message is printed only once.
- The catch test runs **before** the game-over test, so a shape touching the basket is always caught first.

### Rendering
```cpp
glm::mat4 P = glm::ortho(0.0f, (float)window_width, 0.0f, (float)window_height);
// basket
M = translate(basket_position) * scale(vec3(BASKET_HALF_W, BASKET_HALF_H, 1));
// each falling shape
M = translate(shape.position) * scale(vec3(FALL_SIZE));
MVP = P * M;  →  glUniformMatrix4fv(MVP)  →  mesh.draw()
```
The tint is set once to white (no color change). The basket is drawn first, then the falling shapes on top.

---

## Uniforms and Matrices

| Name | Kind | What it does |
|---|---|---|
| `MVP` | `uniform mat4` in `main.vert` | Transforms each vertex from local space to clip space: `gl_Position = MVP * vec4(position, 1)`. Set **once per object** before its draw call. |
| `tint` | `uniform vec4` in `main.frag` | Multiplied with the vertex color. Set to white `(1,1,1,1)`, so colors are unchanged. |
| `S` (scale) | part of `M` | Scales the unit-sized mesh to pixels: `FALL_SIZE` for shapes, `(BASKET_HALF_W, BASKET_HALF_H, 1)` for the basket. |
| `T` (translate) | part of `M` | Moves the scaled mesh to the object's position in window coordinates. |
| `M = T * S` | model matrix | Local space → window (world) space. |
| `P = ortho(0, w, 0, h)` | projection | Window coordinates → clip space `[-1, 1]`. x = 0 → -1, x = w → +1, same for y. |
| `V` (view) | — | Not needed: the "camera" never moves, so it is the identity and is left out (`MVP = P * I * M = P * M`). |

**Order of matrices**: matrices apply right-to-left to the vertex. `T * S * v` first scales `v` around the origin, then translates it. With `S * T`, the translation would also be scaled (a shape at x=500 would end up at x=500·40).

---

## Q&A (Discussion Preparation)

### Uniforms & matrices
**Q1. What new uniforms did you add?**
None. The existing `MVP` (mat4) and `tint` (vec4) are enough. Each object only needs a different `MVP`, which we set before each draw call.

**Q2. What does the `MVP` matrix do?**
It transforms every vertex of the mesh from local space (unit shape at the origin) to clip space. It is `P * M`: `M` places and sizes the object, `P` maps window coordinates to the `[-1, 1]` range OpenGL uses.

**Q3. What does the model matrix `M` do for the basket and for a falling shape?**
Basket: `translate(basket_x, BASKET_Y) * scale(100, 15, 1)` — the 2×2 rectangle becomes 200×30 px and is centered at the basket position. Falling shape: `translate(position) * scale(40)` — the radius-1 shape becomes radius-40 px and is moved to its current position.

**Q4. Why `T * S` and not `S * T`?**
Matrices apply right-to-left. `T * S` scales around the origin first, then moves. `S * T` would move first and then scale the position too, placing the object at the wrong (scaled) place.

**Q5. Why do we use an orthographic projection?**
The game is 2D. `ortho(0, w, 0, h)` makes 1 unit = 1 screen coordinate with the origin at the bottom-left, so positions, sizes and speeds can be written in pixels. There is no perspective (no depth shrinking).

**Q6. Why is there no view matrix?**
The camera never moves, so the view matrix would be the identity. `P * I * M = P * M`.

**Q7. Why is `MVP` uniform and not a vertex attribute?**
A uniform is constant for all vertices of one draw call, which is exactly what we need: every vertex of one shape gets the same transform. An attribute would store a copy per vertex in the buffer, wasting memory and needing a buffer update every frame.

**Q8. Why don't we move the shapes by changing their vertex buffers?**
Updating buffers every frame (`glBufferData`) means sending all vertices to the GPU again. With a model matrix we upload only 16 floats per object; the GPU does the transform in the vertex shader. The mesh stays `GL_STATIC_DRAW`.

**Q9. How can 20 hearts be on screen with only one heart mesh?**
The heart's VAO/VBO/EBO are created once. For each falling heart we set a different `MVP` and call `draw()` again. Same mesh, different transform, multiple draw calls.

**Q10. What is the `tint` uniform used for now?**
It multiplies the vertex color. We set it to white so the shapes keep their original colors. It could be used e.g. to flash the basket on a catch.

**Q11. Why does the projection use the window size but the viewport the framebuffer size?**
The cursor position is in screen coordinates (window size), so the projection uses the same space to keep the basket under the mouse. The viewport is in real pixels (framebuffer size). They differ on high-DPI displays.

### Basket & input
**Q12. How does the basket follow the mouse on the x-axis only?**
Every frame we read `glfwGetCursorPos` and use only `mouse_x`. The basket's y is the constant `BASKET_Y`.

**Q13. How does the basket stay inside the window, even when the mouse is outside?**
We clamp its center to `[BASKET_HALF_W, window_width - BASKET_HALF_W]`. Then its edges `x ± BASKET_HALF_W` are always inside `[0, window_width]`. GLFW still reports the cursor position outside the window (negative or > width), and the clamp handles it.

**Q14. What if the window is narrower than the basket?**
The clamp range would be invalid (min > max). We prevent this with `glfwSetWindowSizeLimits(window, 400, 300, ...)`, which is wider than the basket (200 px) and the shapes (80 px).

**Q15. Why don't we flip `mouse_y` anymore?**
The cursor's y is top-down while our projection is bottom-up, so Phase 1 used `window_height - mouse_y`. The basket ignores the mouse's y, so no flip is needed.

### Spawning & container
**Q16. How do you make exactly one shape appear every second?**
A timer accumulates `delta_time`. When it reaches `SPAWN_INTERVAL` (1 s), we spawn one shape and subtract 1 s. Because it is based on real time, not on frames, it is one per second at any FPS.

**Q17. Why subtract the interval instead of resetting the timer to 0?**
The timer usually passes 1 s by a fraction of a frame (e.g. 1.008 s). Resetting to 0 throws that fraction away and the spawns slowly drift late. Subtracting keeps it.

**Q18. Why `while` and not `if` for spawning?**
If one frame took more than 1 s (e.g. dragging the window), `if` would spawn only one shape and lose the rest. `while` catches up.

**Q19. How is the random x chosen so the shape starts fully inside?**
`std::uniform_real_distribution(FALL_SIZE, window_width - FALL_SIZE)`. The shape's edges are `x ± FALL_SIZE`, so they stay in `[0, window_width]`. The y is `window_height - FALL_SIZE`, so its top touches the top of the window.

**Q20. Why use `std::vector`?**
The number of shapes on screen changes all the time. A vector grows with `push_back` and shrinks with `erase`, so there is no fixed limit like there would be with an array.

**Q21. How do you remove items from a vector while looping over it?**
`it = falling.erase(it);` — `erase` returns an iterator to the element after the removed one. We then `continue` without `++it`. Using the old iterator or incrementing after erase would be a bug (invalid iterator / skipped element).

**Q22. How is the random generator seeded?**
`std::mt19937 rng(std::random_device{}())` — seeded once at startup from a hardware/OS random source, so each run gives different positions. It is created once, not every frame.

### Falling & delta time
**Q23. What is delta time?**
The real time (seconds) between the current frame and the previous one, from `glfwGetTime()`.

**Q24. Why is delta time needed?**
Without it, moving by a fixed amount per frame makes speed depend on FPS. Example: moving 3 px per frame is 180 px/s at 60 FPS but 432 px/s at 144 FPS. With `y -= FALL_SPEED * delta_time`, it is 200 px/s at both: at 60 FPS each frame moves 200 × 1/60 ≈ 3.33 px, at 144 FPS 200 × 1/144 ≈ 1.39 px.

**Q25. What are the units of `FALL_SPEED`?**
Pixels (window units) per second. `speed × seconds = pixels`.

**Q26. What happens when the window is minimized?**
The frame is skipped (`continue`), but `last_time` is still updated, so `delta_time` stays small and the game pauses instead of shapes jumping down when the window is restored.

**Q27. Can a shape pass through the basket without being caught?**
Only if one frame is extremely long. A shape moves `200 × delta_time` per frame; the overlap zone is `2 × (FALL_SIZE + BASKET_HALF_H) = 110 px` tall, so a frame would need to take more than ~0.55 s (under 2 FPS) to jump over it ("tunneling"). At normal frame rates it can't happen. A fix would be to clamp `delta_time` or check the swept path.

### Catching & game over
**Q28. How does the overlap test work?**
Each object is an axis-aligned box (center + half-sizes). Two boxes overlap when on **both** axes the distance between centers is less than the sum of half-sizes: `|dx| < FALL_SIZE + BASKET_HALF_W` and `|dy| < FALL_SIZE + BASKET_HALF_H`. If either fails, there is a gap on that axis.

**Q29. Why both axes and not just one?**
Overlap on x alone means they are in the same column but may be far apart vertically. Both projections must overlap for the boxes to touch.

**Q30. Your shapes are not squares — is the test exact?**
No, it uses each shape's bounding box (±`FALL_SIZE`), which fully contains the shape since all shapes have a radius of about 1. It is a common, cheap approximation; a corner of the box may touch the basket slightly before the shape itself does.

**Q31. Why is `Score: N` printed only once per catch?**
The shape is erased in the same frame it is detected, so it can't be detected again in the next frame.

**Q32. When exactly is the game over?**
When the shape's top edge `y + FALL_SIZE` is below 0, i.e. the whole shape is below the bottom of the window.

**Q33. Why `glfwSetWindowShouldClose` and not `exit()` or `return`?**
It ends the game loop normally, so the clean-up code after the loop runs (delete VAOs/VBOs/EBOs, shader program, window, `glfwTerminate`). `exit()` would skip it.

**Q34. Why `break` after game over?**
To stop processing other shapes, so the game-over message is printed only once and no extra score is added after the game ended.

### General
**Q35. What did you keep from Phase 1?**
The window, the OpenGL 3.3 context, GLAD, the shader program, ESC to quit, `Mesh`/`Shader`, the orthographic projection, and the three shapes (now used as the falling objects).

**Q36. What does one frame do, in order?**
Poll events → compute delta time → get window/framebuffer size (skip if minimized) → update basket from the mouse → spawn → move/catch/game-over → set viewport, clear → compute `P` → draw basket → draw each falling shape → swap buffers.

**Q37. Why are the shape meshes created before the loop and not when a shape spawns?**
Creating buffers is slow and would leak if not destroyed. All instances of a shape look the same, so one mesh per type is created at startup and destroyed at the end.

## How to Test
1. `make run` (use `make rebuild` if CMake complains about the source directory).
2. Move the mouse left/right: the basket follows only on x and stops at both edges; move the mouse outside the window and it stays at the edge.
3. One shape (random star/heart/smiley) appears every second at a random x, fully inside, at the top.
4. Shapes fall at a steady speed.
5. Catch a shape: it disappears and `Score: N` is printed once.
6. Miss a shape: when it fully leaves the bottom, `Game Over! Final score: N` is printed and the window closes.
7. `ESC` still quits at any time.
