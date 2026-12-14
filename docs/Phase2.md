# Phase 2 — Simple Game Engine

## Objective
Build a simple, reusable 3D game engine with an **Entity Component System (ECS)** architecture. The engine:
- loads (deserializes) a scene from an external data file;
- draws it with a forward renderer that supports transparency, a sky and post-processing;
- lets the user fly around the scene with camera controls.

Changing the scene never requires recompiling: the same `lab3.exe` runs every scene in `config/`.

## How to Run
```bat
make run                                        :: the main demo, config/scene.jsonc
make run CONFIG=config/scene-ortho.jsonc        :: orthographic camera + grayscale
make run CONFIG=config/scene-postprocess-chain.jsonc   :: three post-processing effects chained
```
The program runs **from the project root**, since every path in the scene files is relative to it (`assets/...`).
It can also be started by hand:
```bat
build\lab3.exe -c config/scene.jsonc            :: -c: the scene file to load
build\lab3.exe -c config/scene.jsonc -f 60 -s shot.png   :: render 60 frames, save the last one as a PNG, quit
```

### Controls
| Input | Action |
|---|---|
| Hold left mouse button + move | Look around (the cursor is hidden while held) |
| `W` / `S` | Move forward / backward |
| `A` / `D` | Move left / right |
| `Q` / `E` | Move up / down |
| `Left Shift` (held) | Move faster |
| `ESC` | Quit |

## Requirement Checklist
| Requirement | Where |
|---|---|
| General-purpose engine (not tied to one game) | Generic components and systems are created by name from the scene file, and the renderer knows nothing about the game. The three demo scenes are different setups run by the same exe. |
| Scene loaded from a data file, no recompiling | `main.cpp` reads a JSON file given by `-c`. Its `assets`, `renderer`, `systems` and `world` sections are deserialized by `Application::load_scene` |
| Asset paths (shaders, textures, models) | `scene.assets.shaders/textures/meshes` |
| Entities and their components | `scene.world`, with `Entity::deserialize` and `create_component` |
| Systems and their configuration | `scene.systems` (`create_system`) and `scene.renderer` (`ForwardRenderer::setup`) |
| Rendering configuration and pipeline states | `pipelineState` in each material, plus `scene.renderer` |
| Sky texture and shader | `scene.renderer.sky.material`, a textured material (shader + sky texture + sampler + pipeline state) |
| Post-processing shaders and configuration | `scene.renderer.postprocess`: a list of fragment shaders with their uniform values |
| ECS world, entities with many components | `engine/ecs/` (`World`, `Entity`, `Component`) |
| Scene graph, parent-child, relative transforms | `children` in the scene file, `Entity::parent` and `Entity::get_local_to_world_matrix` |
| Mesh Renderer component | `engine/components/mesh-renderer.*` |
| Camera component (perspective/orthographic, FOV, ortho height, near/far) | `engine/components/camera.*` |
| Asset management with loader classes | `AssetLoader<T>` (`engine/asset-loader.*`) for shaders, textures, samplers, meshes and materials |
| Tinted and textured materials | `TintedMaterial` and `TexturedMaterial` (`engine/material/material.*`) |
| Pipeline state: culling, depth test, blending, color/depth masks | `PipelineState` (`engine/material/pipeline-state.*`) |
| Forward renderer: opaque → sky → transparent (far to near) → post-processing | `ForwardRenderer::update` (`engine/systems/forward-renderer.cpp`) |
| Camera navigation | `FreeCameraControllerSystem` (from the Lab 3 camera controller) |

---

## Architecture

```
                 ┌─────────────── Application ───────────────┐
 config.jsonc ─► │ window, game loop, Input, systems, renderer │
                 └──────┬──────────────┬────────────────┬─────┘
                        │ owns         │ runs           │ runs last
                      World      System (base)     ForwardRenderer (a System)
                        │          ├ MovementSystem
                   Entity*         └ FreeCameraControllerSystem
     (name, parent, Transform, components)
                        │
               Component* (base) ──┬ CameraComponent
                                   ├ MeshRendererComponent ──► Mesh*, Material*
                                   ├ FreeCameraControllerComponent
                                   └ MovementComponent

 Assets, each managed by an AssetLoader<T> (name → T*):
   ShaderProgram, Texture2D, Sampler, Mesh, Material (base) ──┬ TintedMaterial
                                              │               └ TexturedMaterial (+ Texture2D*, Sampler*)
                                              └ PipelineState
```

### Folder layout
| Path | Contents |
|---|---|
| `main.cpp` | Parses the arguments, reads the JSON scene file, runs the `Application` |
| `engine/application.*` | Window and OpenGL context, scene loading, game loop, delta time, screenshots, clean-up |
| `engine/input.*` | Keyboard and mouse state of this frame and the previous one, mouse delta, cursor lock |
| `engine/deserialize-utils.*` | Reads glm vectors from JSON, maps OpenGL constant names (`"GL_LEQUAL"`) to values, converts degrees to radians |
| `engine/asset-loader.*` | `AssetLoader<T>` and `deserialize_all_assets` |
| `engine/shader/` | `ShaderProgram`: compile, link, cached uniform locations, `set(name, value)` overloads |
| `engine/mesh/` | `Vertex` (position, color, tex coord, normal), `Mesh` (VAO/VBO/EBO); `mesh_utils`: OBJ loader and builtin meshes |
| `engine/texture/` | `Texture2D` + image loading (stb_image); `Sampler` |
| `engine/material/` | `PipelineState`, `Material`, `TintedMaterial`, `TexturedMaterial` |
| `engine/ecs/` | `Transform`, `Component`, `Entity`, `World` |
| `engine/components/` | The component types and `create_component` (type name → new component) |
| `engine/systems/` | `System`, `create_system`, the movement and camera controller systems, and the forward renderer |
| `engine/vendor-impl.cpp` | Compiles the implementation of the single-header libraries (once) |
| `shapes/` | The team's Phase 1 shapes (star, heart, smiley), available as builtin meshes |
| `assets/shaders/` | `mesh.vert`, `tinted.frag`, `textured.frag`, `fullscreen.vert`, `postprocess/*.frag` |
| `assets/textures/`, `assets/models/` | Demo textures (PNG) and models (OBJ), made by `tools/generate_assets.py` |
| `config/` | The scene files |

### Third-party libraries (in `vendor/`)
None of them does any rendering, which is all done by our OpenGL code.

| Library | Used for |
|---|---|
| GLFW, GLAD, GLM | Window/input, the OpenGL loader and math (as in the labs) |
| nlohmann/json 3.11.3 (`vendor/json`) | Parsing the scene file (comments allowed) |
| stb_image 2.34, stb_image_write 1.19 (`vendor/stb`) | Decoding PNG/JPG textures; saving screenshots |
| tinyobjloader 2.0.0rc13 (`vendor/tinyobj`) | Parsing OBJ model files |

---

## ECS
- **World** (`engine/ecs/world.*`): the list of all entities. It creates them (`add_entity`) and deletes them.
  - Removal is deferred: `mark_for_removal` only records the entity, and `delete_marked_entities` deletes it at the end of the frame. A system may be looping over the list when it asks for a removal, and deleting right away would break that loop.
  - Children of a removed entity are removed too, so no parent pointer is left dangling.
- **Entity** (`engine/ecs/entity.*`): a name, a parent pointer, a `Transform` relative to the parent, and a list of components.
  - `add_component<T>()` attaches a component.
  - `get_component<T>()` returns the first component of type T, found with `dynamic_cast`.
  - Entities can only be created by the world: the constructor is private and `World` is a friend.
- **Component** (`engine/ecs/component.hpp`): an abstract base class with an `owner` pointer and a pure virtual `deserialize(json)`. Components hold **data only**; **systems** hold the logic.
- **Transform** (`engine/ecs/transform.hpp`): position, rotation (Euler angles: pitch, yaw, roll) and scale.
  - `to_mat4()` returns `T · R · S`, with `R = Ry(yaw) · Rx(pitch) · Rz(roll)`.
  - Read right to left: scale first, then rotate, then translate.

### Scene graph
`get_local_to_world_matrix()` multiplies the parent's local-to-world matrix by the entity's own local matrix, recursively up to the root:
```
M_world(moon) = M_local(solar-system) · M_local(planet-pivot) · M_local(moon)
```
Because the motion of an entity is applied to its *local* transform, its children follow it. In `config/scene.jsonc`:
- `solar-system` spins around Y, so the sun and the planet's pivot turn with it;
- `planet-pivot` spins faster, so the planet and moon orbit within the system.

The same mechanism places the brick tower's parts and the glass panes relative to their groups.

## Components
| Type name (scene file) | Class | Data |
|---|---|---|
| `"Camera"` | `CameraComponent` | `cameraType` (`"perspective"`/`"orthographic"`), `fovY` (degrees), `orthographicHeight`, `near`, `far` |
| `"Mesh Renderer"` | `MeshRendererComponent` | `mesh` and `material`: names of assets |
| `"Free Camera Controller"` | `FreeCameraControllerComponent` | `rotationSensitivity` (radians per pixel), `positionSensitivity` (units/s, number or `[x, y, z]`), `speedupFactor` |
| `"Movement"` | `MovementComponent` | `linearVelocity` (units/s), `angularVelocity` (degrees/s) |

**The camera** has no position or direction of its own: they come from its entity's transform. It looks down its local −Z axis with its local +Y as "up".
- **View matrix:** take the entity's local-to-world matrix `M`. Transform the eye `M·(0,0,0,1)`, a point in front of it `M·(0,0,−1,1)` and the up direction `M·(0,1,0,0)`. Pass these to `glm::lookAt`. Points use w = 1 (they are translated); directions use w = 0 (they are not).
- **Perspective projection:** `glm::perspective(fovY, aspect, near, far)`.
- **Orthographic projection:** `glm::ortho(±h/2·aspect, ±h/2, near, far)`. The visible height `h` stays fixed, and the width follows the window's aspect ratio so nothing is stretched.

## Systems
| Type name | Class | What it does every frame |
|---|---|---|
| `"free-camera-controller"` | `FreeCameraControllerSystem` | Finds the first entity with a camera and a free camera controller, then rotates it with the mouse and moves it with the keys (details below) |
| `"movement"` | `MovementSystem` | `position += linearVelocity·dt`, `rotation += angularVelocity·dt` for every entity with a `Movement` component |
| (the `"renderer"` section) | `ForwardRenderer` | Draws the frame (see below). It runs after the other systems |

> **Added after Phase 2 (for the game, see [Game.md](Game.md)):**
> - **Registration:** `register_component_type(name, factory)` and `register_system_type(name, factory)` let code outside the engine add its own types without editing these factories. The game registers its types from `main.cpp`.
> - **New engine types:** the `Collider` and `Character Controller` components and the `"collision"` and `"character-controller"` systems.
>
> The demo scenes do not use any of them.

Systems run in the order of the `systems` list in the file. Every speed is per second and multiplied by the frame's delta time, so motion does not depend on the frame rate.

**The free camera controller** works as follows:
- While the left button is held, the cursor is locked and the mouse delta changes pitch (`rotation.x`) and yaw (`rotation.y`).
- The pitch is clamped just below ±90° so the camera never flips upside down.
- The movement directions are the camera's own front, right and up axes: its local −Z, +X and +Y, transformed by its matrix with w = 0.

## Assets
Each asset type has an `AssetLoader<T>`. It is a class with only static members, so there is exactly one map from asset name to asset per type for the whole program (a singleton):
- `AssetLoader<T>::deserialize(json)` loads all assets of that type from the scene file.
- `get(name)` returns a shared asset, and prints an error and returns `nullptr` if the name is unknown.
- `clear()` frees them all.

Components, materials and the renderer refer to assets **by name**, so one mesh, texture or material can be shared by many entities and loaded only once. `deserialize_all_assets` loads materials last, since they refer to shaders, textures and samplers.

| Asset | Scene file | Notes |
|---|---|---|
| `ShaderProgram` | `"name": {"vs": "...vert", "fs": "...frag"}` | Compile/link errors are printed. Uniform locations are cached in a map |
| `Texture2D` | `"name": "path.png"` | Loaded as RGBA8, flipped vertically (images store the top row first, OpenGL expects the bottom row first), with mipmaps |
| `Sampler` | `"name": {"MIN_FILTER": "GL_LINEAR_MIPMAP_LINEAR", "WRAP_S": "GL_REPEAT", ...}` | Key = parameter without its `GL_TEXTURE_` prefix. Strings are OpenGL constants, numbers are floats (LOD), arrays are colors (`BORDER_COLOR`) |
| `Mesh` | `"name": "path.obj"` or `"builtin:cube"` | OBJ: positions, UVs, normals, colors. Builtins: `cube`, `sphere`, `plane`, `star`, `heart`, `smiley` |
| `Material` | `"name": {"type": "tinted" or "textured", ...}` | See below |

**Samplers vs textures:**
- A texture is only the image.
- A sampler object holds the filtering and wrapping options. When bound to a texture unit, it overrides the options stored in the texture bound to that unit.
- So the same texture can be sampled differently by different materials. In the demo, the `checkers` texture uses the `pixelated` sampler (nearest filtering) and the ground uses `default` (trilinear).

**OBJ loading:**
- In an OBJ face, each corner picks a position, a UV and a normal *separately* (`f 1/2/3`). OpenGL needs one index per complete vertex.
- So each distinct (position, UV, normal) triple becomes one `Vertex`, and a map reuses vertices that were already created.
- Indices are 32-bit (`GL_UNSIGNED_INT`), so models can have more than 65535 vertices. A 16-bit overload of `Mesh::create` keeps the Phase 1 shape files unchanged.

## Materials and Pipeline State
```jsonc
"glass": {
    "type": "textured",           // "tinted" or "textured"
    "shader": "textured",         // shader asset
    "texture": "glass",           // (textured) texture asset
    "sampler": "default",         // (textured) sampler asset
    "tint": [1, 1, 1, 1],         // multiplied with the vertex/texture color
    "alphaThreshold": 0.0,        // (textured) fragments with a lower alpha are discarded
    "transparent": true,          // drawn after the sky, sorted far to near
    "pipelineState": {
        "faceCulling":  { "enabled": false, "culledFace": "GL_BACK", "frontFace": "GL_CCW" },
        "depthTesting": { "enabled": true, "function": "GL_LEQUAL" },
        "blending":     { "enabled": true, "equation": "GL_FUNC_ADD",
                          "sourceFactor": "GL_SRC_ALPHA", "destinationFactor": "GL_ONE_MINUS_SRC_ALPHA",
                          "constantColor": [0, 0, 0, 0] },
        "colorMask": [true, true, true, true],
        "depthMask": false
    }
}
```
- `Material::setup()` applies the pipeline state and uses the shader.
- `TintedMaterial` adds the `tint` uniform.
- `TexturedMaterial` binds the texture and sampler to unit 0 and sets the `tex` and `alphaThreshold` uniforms.
- `PipelineState::setup()` sets **every** option, enabling or disabling it, so no state leaks from one draw call to the next.

What the demo materials show:
- **Opaque** (`ground`, `bricks`, `gold`, ...): back-face culling and depth testing.
- **Two-sided** (`shape`): culling disabled, because the Phase 1 shapes are flat and should be seen from behind too.
- **Alpha-blended** (`glass`, `red-glass`, ...): `SRC_ALPHA, ONE_MINUS_SRC_ALPHA`, with `depthMask: false` so a transparent surface does not hide what is drawn after it.
- **Additive + color mask** (`ghost`): `ONE, ONE` blending and `colorMask: [true, false, true, true]`. The green channel is never written, so the sphere tints things magenta.
- **Sky** (`sky`): culls the *front* faces and uses `GL_LEQUAL` (see below).

## Forward Renderer
Configured by the `renderer` section:
```jsonc
"renderer": {
    "clearColor": [0.1, 0.1, 0.15, 1.0],
    "sky": { "material": "sky", "mesh": "optional mesh asset (default: builtin sphere)" },
    "postprocess": [
        { "fs": "assets/shaders/postprocess/vignette.frag", "uniforms": { "strength": 0.7 } }
        // more effects are applied in order; "vs" can override the default fullscreen.vert
    ]
}
```
Every frame (`ForwardRenderer::update`):
1. **Collect.** Find the camera. Make a `RenderCommand` (world matrix, world-space center, mesh, material) for each entity with a valid mesh renderer, and split the commands into opaque and transparent lists by `material->transparent`.
2. **Sort.** Depth = `dot(center − eye, forward)`, the distance along the camera's view direction.
   - Opaque objects are sorted **near → far**. This is not needed for correctness, but near objects fill the depth buffer first, so hidden fragments behind them fail the early depth test before their fragment shader runs.
   - Transparent objects are sorted **far → near**. Blending mixes a surface with what is *already* in the framebuffer, so what is behind must be drawn first (the painter's algorithm). Drawn in the wrong order, a near pane would be drawn first and a far pane would then be blended *over* it.
3. **Clear.** Bind the target: the post-processing framebuffer, or the window. Set the viewport, enable the color and depth masks (a material may have disabled them, and masks also affect `glClear`), then clear color and depth.
4. **Opaque objects.** For each command: `material->setup()`, set `MVP = P·V·M`, draw.
5. **Sky.** A sphere centered on the camera, drawn with the sky material.
6. **Transparent objects.** Same as step 4, in the sorted order.
7. **Post-processing.** Run the effects, if any (see below).

### Sky
- The sky sphere follows the camera, so the camera can never reach it.
- We are *inside* the sphere, so its outward-facing triangles appear clockwise and count as back faces. The sky material therefore culls **front** faces.
- To keep it behind everything, an extra matrix after the projection replaces `z` with `w`. After the perspective divide, `z/w = 1`, so every sky fragment has depth exactly 1, the far plane.
- With depth function `GL_LEQUAL`, sky fragments pass only where the depth buffer still holds the cleared value 1, i.e. where no opaque object was drawn.
- Drawing the sky *after* the opaque objects means hidden sky pixels are rejected by the depth test and never shaded.
- It is drawn *before* the transparent objects so they can blend over it.
- `depthMask: false` because the sky never needs to hide anything.
```
always_behind = | 1 0 0 0 |
                | 0 1 0 0 |
                | 0 0 0 1 |   ← z' = w
                | 0 0 0 1 |
MVP_sky = always_behind · P · V · translate(eye) · scale(r)
```
The sky texture is an equirectangular image (u = longitude, v = latitude), which wraps around the UV sphere. Its sampler repeats horizontally and clamps vertically at the poles.

### Post-processing
- When effects are configured, the scene is drawn into an offscreen **framebuffer** instead of the window. It has two attachments: an RGBA8 color texture and a 24-bit depth texture. The textures are recreated when the window is resized.
- Each effect is a fragment shader run over a **fullscreen triangle**:
  - `fullscreen.vert` makes up the 3 vertices from `gl_VertexID`, so no vertex buffer is needed, though OpenGL still requires an (empty) VAO to be bound.
  - One big triangle that is clipped to the screen covers the screen with no diagonal seam, unlike two triangles forming a quad.
- **Chaining:** there are two framebuffers. Effect *i* reads color texture `i % 2` and writes into the other framebuffer, or into the window (framebuffer 0) if it is the last effect ("ping-pong").
- **Uniforms sent to every effect:**
  - `tex`: the input image, on unit 0;
  - `depth_tex`: the scene depth, on unit 1;
  - `screen_size`, `time`;
  - the effect's own `uniforms` from the file (number → float, boolean → int, array of 2/3/4 → vecN).
- The shaders declare default uniform values (e.g. `uniform float strength = 0.6;`).
- Depth testing, culling and blending are disabled for these passes. The post-processing sampler uses linear filtering and clamps at the edges.

| Effect | File | Uniforms |
|---|---|---|
| Grayscale | `postprocess/grayscale.frag` | `strength` (0–1) |
| Vignette | `postprocess/vignette.frag` | `strength`, `radius` |
| Chromatic aberration | `postprocess/chromatic-aberration.frag` | `strength` (pixels) |
| Radial blur | `postprocess/radial-blur.frag` | `strength` |

## Scene File Reference
```jsonc
{
    "window": { "title": "...", "size": { "width": 1280, "height": 720 }, "fullscreen": false },
    "scene": {
        "assets":   { "shaders": {...}, "textures": {...}, "samplers": {...}, "meshes": {...}, "materials": {...} },
        "renderer": { "clearColor": [...], "sky": {...}, "postprocess": [...] },
        "systems":  [ { "type": "free-camera-controller" }, { "type": "movement" } ],
        "world": [
            {
                "name": "parent",
                "position": [0, 0, 0], "rotation": [0, 0, 0], "scale": [1, 1, 1],   // rotation in degrees, scale may be a number
                "components": [ { "type": "Mesh Renderer", "mesh": "cube", "material": "bricks" } ],
                "children": [ { "name": "child", "position": [0, 2, 0], ... } ]      // relative to the parent
            }
        ]
    }
}
```
- Comments (`//`, `/* */`) are allowed.
- Every field is optional and has a default.
- Errors do not crash the engine; they are printed. Examples: an unknown asset/component/system name, a missing file, a shader compile error, a value of the wrong type.

## Demo Scenes
| File | Shows |
|---|---|
| `config/scene.jsonc` | Textured ground, brick tower (a hierarchy), pixelated spinning torus, the solar system (3-level scene graph), the Phase 1 shapes turning on pedestals (two-sided), overlapping red/green/blue panes and glass windows (sorted transparency), an additive ghost (color mask), sky, vignette |
| `config/scene-ortho.jsonc` | Orthographic camera at an isometric angle, builtin meshes only, no sky (clear color), partial grayscale |
| `config/scene-postprocess-chain.jsonc` | A spinning ring of cubes, a torus and the heart, with chromatic aberration → radial blur → vignette |

## Changes to Earlier Code
- `mesh.hpp` / `shader.hpp` moved to `engine/mesh/mesh.*` / `engine/shader/shader-program.*`.
  - `Vertex` gained `tex_coord` and `normal`, placed **after** `color` so the shapes' `{position, color}` initializers still compile.
  - Indices are now 32-bit.
- `shapes/smiley.cpp`: the eyes and mouth are placed at z = 0.01. With depth testing on, parts at exactly the same depth as the face would flicker (z-fighting).
- The 2D catching game was replaced (see [CatchGame.md](CatchGame.md)); the basket mesh and `shaders/main.*` were removed.
- `build/` is no longer tracked by git; the delivery rules exclude build files.

## How to Test
1. `make run`. The main scene appears with the sky, the ground and all the objects; the torus, the solar system and the shapes move.
2. Hold the left mouse button and move the mouse to look around. Use `WASD`/`QE` to fly, and `Shift` to go faster.
3. Look through the colored panes from the front and from behind: the blending stays correct from both sides, because the sort uses the current camera.
4. Walk around the Phase 1 shapes: they are visible from behind (culling off for their material).
5. Resize the window: the image adapts, and the post-processing targets are recreated.
6. Edit `config/scene.jsonc` (e.g. move an entity, change a tint, remove the vignette) and run again without building.
7. `make run CONFIG=config/scene-ortho.jsonc` and `make run CONFIG=config/scene-postprocess-chain.jsonc`.
8. Automated check: `build\lab3.exe -c config/scene.jsonc -f 60 -s shot.png` saves a frame and exits with code 0.

---

## Q&A (Discussion Preparation)

### Architecture
**Q1. What is an ECS and why use it?**
Entities are just containers (an identity, a place in the scene graph). Components are data attached to them. Systems are the logic that runs on entities with certain components. New behavior comes from combining components rather than from deep class hierarchies, and the same engine supports different games: a new game adds components and systems instead of changing the renderer.

**Q2. Why are components data-only and the logic in systems?**
A system processes every entity with the relevant component in one place. For example, the renderer handles all mesh renderers together, so it can sort them, which a component drawing itself could not do. It also keeps the components trivial to deserialize.

**Q3. How is a component created from the file when its type is only known at run time?**
`create_component(type)` maps the type string to `new XComponent()`. Then the virtual `deserialize(json)` reads that component's fields. Systems use `create_system`, and materials `create_material_from_type`, in the same way.

**Q4. How does `get_component<T>()` find a component?**
It loops over the entity's components and returns the first one for which `dynamic_cast<T*>` succeeds. `dynamic_cast` checks the real type of the object at run time, which works because `Component` has a virtual destructor (so it is polymorphic).

**Q5. Why does the world delete entities at the end of the frame instead of immediately?**
A system may request the removal while it is looping over the entity list. Deleting right away would invalidate the loop and leave dangling pointers in the same frame. `mark_for_removal` + `delete_marked_entities` defers it to a safe point. Children are removed too, so no entity is left with a dangling parent pointer.

### Transforms & scene graph
**Q6. How is the local-to-world matrix computed?**
`M_world = M_world(parent) · T · R · S`, recursively up to the root. A child's transform is relative to its parent, so moving or rotating the parent moves all its descendants.

**Q7. Why `T · R · S` and in this order?**
Matrices apply right to left: scale around the local origin, then rotate, then translate to the position. Scaling after rotating would skew the object; translating before rotating would orbit it around the parent's origin.

**Q8. How is the rotation built from Euler angles?**
`R = Ry(yaw) · Rx(pitch) · Rz(roll)`. For a camera this means "tilt up or down, then turn around the world's up axis", so changing yaw never tilts the horizon. Angles are degrees in the file and radians in memory.

**Q9. Why does the planet orbit the sun in the demo without any orbit code?**
`planet-pivot` is a child of `solar-system` placed at x = 4, and only the pivots have `Movement` components that rotate them. Rotating a parent rotates its children's positions around the parent's origin.

### Camera
**Q10. Where is the camera's position and direction stored?**
In its entity's transform. The camera component only stores projection settings. The view matrix is built with `lookAt` from `M·(0,0,0,1)` (eye), `M·(0,0,−1,1)` (a point in front) and `M·(0,1,0,0)` (up).

**Q11. Why w = 1 for the eye and w = 0 for the up vector?**
Points must be translated by the matrix, and directions must not. With w = 0, the translation column is multiplied by 0.

**Q12. Perspective vs orthographic?**
- **Perspective:** a viewing frustum. Distant objects look smaller; the parameters are the vertical FOV, aspect ratio, near and far.
- **Orthographic:** a box. Size does not depend on distance; we fix the visible height and derive the width from the aspect ratio.

**Q13. Why use the framebuffer size for the aspect ratio?**
It is the real size of the image in pixels, the same one used for `glViewport`. On high-DPI screens it differs from the window size.

### Assets & materials
**Q14. Why an asset loader instead of letting each component load its own files?**
Assets are shared: one cube mesh or material is used by many entities. A map from name to asset loads each asset once, lets components refer to it by name, and frees everything in one place at the end.

**Q15. What is the difference between a texture and a sampler?**
The texture holds the pixels. The sampler holds how they are read: filtering (nearest/linear/mipmaps) and wrapping (repeat/clamp). A sampler bound to a unit overrides the texture's own parameters, so one texture can look sharp or pixelated depending on the material.

**Q16. What are mipmaps and which filter uses them?**
Mipmaps are pre-shrunk copies of the texture (1/2, 1/4, ...). With `GL_LINEAR_MIPMAP_LINEAR`, a distant surface reads from the level whose texel size matches the pixel size, blending between two levels. This avoids the shimmering/aliasing of sampling a large texture sparsely.

**Q17. Why flip images when loading?**
Image files store the top row first. OpenGL's texture coordinate v = 0 is the first row in memory and is treated as the bottom. Flipping makes v = 0 the bottom of the image.

**Q18. What is a material and why does it contain a pipeline state?**
Everything that decides how a surface looks, apart from its geometry: a shader, its uniform values and textures, and how the fixed-function stages (culling, depth, blending, masks) must be configured. Glass needs blending and no depth writes; the sky needs front-face culling and `GL_LEQUAL`. Putting this in the material lets each object get the right state automatically.

**Q19. Why does `PipelineState::setup` set every option, even the disabled ones?**
OpenGL is a state machine: a state set for the previous draw call stays until changed. If glass enables blending and the next opaque object only "doesn't mention" blending, it would be blended too. Explicitly disabling avoids such leaks.

**Q20. Tinted vs textured material?**
- **Tinted:** color = vertex color × `tint`.
- **Textured:** color = texture × vertex color × `tint`, and fragments with alpha below `alphaThreshold` are discarded (sharp cut-outs that need no sorting).

`TexturedMaterial` inherits from `TintedMaterial` and adds the texture, the sampler and the threshold.

### Pipeline states
**Q21. What does back-face culling do and when do we disable it?**
Triangles are front-facing when their vertices appear counter-clockwise on screen (`GL_CCW`). Culling skips back-facing ones, which cannot be seen on closed objects, saving about half the work. We disable it for flat objects that must be seen from both sides (the Phase 1 shapes, glass panes).

**Q22. What does the depth test do?**
For each pixel, the depth buffer stores the depth of the closest surface drawn so far. A new fragment is kept only if it passes the comparison (`GL_LESS`/`GL_LEQUAL`: closer or equal). The nearest surface therefore wins regardless of drawing order (for opaque objects).

**Q23. What does the blend function `SRC_ALPHA, ONE_MINUS_SRC_ALPHA` compute?**
`result = α·src + (1 − α)·dst`. The new color covers a fraction α of what is behind it. `ONE, ONE` (the ghost) computes `src + dst`: additive, which brightens and is order-independent.

**Q24. Why do transparent materials set `depthMask: false`?**
A transparent surface should not hide what is behind it. If it wrote its depth, an object behind it drawn later would fail the depth test and disappear instead of showing through. Depth testing stays **on**, so transparent objects are still hidden by opaque ones in front.

**Q25. Why must transparent objects be sorted far to near?**
Blending combines the new fragment with what is *already* in the framebuffer, so what is behind must be in the framebuffer first. Opaque objects don't need this because the depth test resolves visibility.

**Q26. What is the color mask used for in the demo?**
`colorMask: [true, false, true, true]` on the additive ghost: the green channel is never written, so it only adds red and blue. Masks are also why the renderer re-enables both masks before `glClear`, which respects them too.

**Q27. Sorting by the center: when can it fail?**
Large or intersecting transparent objects can't be ordered correctly by a single point per object (part of A is in front of B, part behind). Fixes include splitting the objects or order-independent transparency, which are beyond this phase.

### Sky
**Q28. How is the sky always behind everything?**
An extra matrix after the projection sets z = w, so the depth is z/w = 1 (the far plane). With `GL_LEQUAL` the sky only passes where the depth buffer still has the cleared value 1. The sphere is centered on the camera, so it never gets closer.

**Q29. Why is the sky drawn after the opaque objects and before the transparent ones?**
- After the opaque objects: covered sky pixels fail the depth test early and are never shaded.
- Before the transparent objects: they blend over the sky, which must already be in the framebuffer.

**Q30. Why does the sky material cull front faces?**
The camera is inside the sphere. The sphere's triangles are counter-clockwise when seen from outside, so from inside they appear clockwise (back faces). Culling the front faces keeps the inside.

### Post-processing
**Q31. What is a framebuffer and why do we need one here?**
A framebuffer is a render target: a set of attached images (color, depth). We draw the scene into our own framebuffer whose color attachment is a texture. An effect can then *read* the whole image as a texture while writing the result somewhere else.

**Q32. Why one triangle instead of a quad for the fullscreen pass?**
A triangle with vertices (−1,−1), (3,−1), (−1,3) covers the whole screen after clipping. It needs no vertex buffer (positions come from `gl_VertexID`) and has no diagonal edge where pixels would be shaded twice.

**Q33. How are several effects chained?**
With two framebuffers used in turns ("ping-pong"): effect *i* reads texture `i % 2` and writes to the other one. The last effect writes to the window. A texture can't be read and written in the same pass.

**Q34. What happens when the window is resized?**
The framebuffer textures must match the screen size. The renderer compares the current framebuffer size with the size it created the targets for, and recreates them when it changes.

### Scene file
**Q35. Why a data file instead of building the scene in C++?**
The scene can be changed (or a whole new one made) without recompiling, by non-programmers too. Assets, entities, systems and render settings are all data. The engine code stays generic.

**Q36. How does the file refer to OpenGL constants?**
By name (`"GL_LEQUAL"`, `"GL_SRC_ALPHA"`). `gl_enum_from_name` maps each name to its value, and an unknown name prints an error and keeps the default.

**Q37. What happens with a mistake in the file?**
- Syntax errors are reported with the line and column.
- Unknown names (assets, components, systems, material types, constants) and missing files are printed, and that item is skipped.
- A value of the wrong type is reported as "Error in the scene file" and the program exits cleanly.

In no case does it crash.
