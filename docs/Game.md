# Shape Hunt — the Game on the Engine

## Objective
A small open-world game built on the Phase 2 engine, following the team's proposal: **a character walks around the map and collects items**.

You walk around a walled village and collect the team's Phase 1 shapes (stars, hearts and smileys). Collect **all 10 shapes before the 90-second timer runs out**.

- **Win:** every item is collected.
- **Lose:** the time reaches 0.

When the game ends the controls freeze. `R` starts a new game.

The game follows every Phase 2 rule:
- **The engine stays general-purpose.** The game is a set of new components and systems that the scene file creates by name. The forward renderer, materials and shaders are not changed.
- **All the game's data is in `config/game.jsonc`:** the map, the items, the time limit and the HUD. Nothing is hard-coded.
- **The Phase 2 demo scenes are unchanged** and still use the free camera (`make run`).

## How to Run
```bat
make play                                       :: = build\lab3.exe -c config/game.jsonc
build\lab3.exe -c config/game.jsonc -f 60 -s shot.png   :: render 60 frames, save a screenshot, quit
```

### Controls
| Input | Action |
|---|---|
| `W` / `S` (or `↑` / `↓`) | Walk forward / backward |
| `A` / `D` | Strafe left / right |
| Hold left mouse + move, or `←` / `→` | Turn |
| `Left Shift` (held) | Sprint |
| `R` | Restart |
| `ESC` | Quit |

### What you see
- **The character:** a blue body with a head and a dark visor on its front. The camera follows from behind and above.
- **The items:** spinning Phase 1 shapes, each with a glowing yellow beam above it, so they can be found from far away. Some are hidden behind houses.
- **The HUD**, at the top of the screen:
  - a row of 10 slots, gray until an item is collected, then gold;
  - a cyan time bar that shrinks to the left.
- **The window title:** `Shape Hunt | Items 4/10 | Time 1:12`, then `YOU WIN!` or `TIME'S UP!`.
- **The console:** a message for every item and for the result.

---

## What Was Added
| File | What |
|---|---|
| `engine/components/collider.hpp` | `Collider` component: a sphere or a box, with the `solid` / `dynamic` flags |
| `engine/physics/collision.*` | World-space sphere/box, `sphere_vs_sphere`, `sphere_vs_box` (with push-out vector) |
| `engine/systems/collision-system.*` | `"collision"`: pushes dynamic spheres out of solid colliders |
| `engine/components/character-controller.hpp` | `Character Controller` component: speeds, turn sensitivity, bounds, enabled |
| `engine/systems/character-controller-system.*` | `"character-controller"`: walk / strafe / turn on the ground |
| `engine/components/component-deserializer.*`, `engine/systems/system.*` | `register_component_type` / `register_system_type` |
| `engine/application.*` | `request_reload()`: reload the scene at the end of the frame |
| `game/components/collectible.hpp` | `Collectible` tag component |
| `game/components/hud.hpp` | `Progress Slot` and `Timer Bar` components |
| `game/systems/collect-game-system.*` | `"collect-game"`: the rules, the HUD, the title |
| `game/register-game.*` | `register_game_types()`, called by `main.cpp` |
| `config/game.jsonc` | The game scene |

The new engine parts (colliders, collision, character controller, reload) are not about this game: any 3D game can use them. Only `game/` knows the rules of Shape Hunt.

## Plugging the Game into the Engine
In Phase 2, `create_component` and `create_system` were fixed lists of type names inside the engine. Adding a game's types to those lists would make the engine depend on the game. Instead:
- The engine has a **registry**: `register_component_type(name, factory)` and `register_system_type(name, factory)` store a function that creates the object, in a map from name to function.
- `create_component(type)` first checks the engine's own types, then the registry, and only then prints "Unknown component type".
- `main.cpp` calls `register_game_types()` before loading the scene. The engine never includes a `game/` header.

```
main.cpp ──► register_game_types() ──► registry: "Collectible" → new CollectibleComponent, "collect-game" → new CollectGameSystem, ...
scene file "type": "collect-game" ──► create_system ──► engine list? no ──► registry? yes ──► new CollectGameSystem
```

## Colliders and Collision
### The `Collider` component
| Field | Meaning |
|---|---|
| `shape` | `"sphere"` (`radius`) or `"box"` (`halfSize`, default 0.5 = the unit cube mesh) |
| `center` | Offset in the entity's local space |
| `solid` | Others cannot enter it (walls, houses, tree trunks) |
| `dynamic` | It moves and is pushed out of solid colliders (the player) |

A collider with neither flag is a **trigger**: systems test it for overlaps, but nothing blocks it (the items).

The shape is written in **local space**, so it follows the entity's transform and its parents like a mesh does. The box collider of `house-1/walls` uses the default half size 0.5, and the entity's scale `[4, 3, 4]` makes it a 4×3×4 box.

### From local to world space (`engine/physics/collision.cpp`)
- **Sphere:**
  - center = `M · (center, 1)`;
  - radius × the largest scale of `M`. The scales are the lengths of the columns of `M`, which are the local axes in world space.
- **Box:** an **axis-aligned box (AABB)** in world space. Its extent along world axis *i* is `Σ_j |M[j][i]| · halfSize[j]`, the AABB around the rotated box. With no rotation (or a multiple of 90°) this is exact.

### Overlap tests
- **Sphere–sphere:** `|c₁ − c₂|² < (r₁ + r₂)²`. Squared lengths are compared, so no square root is needed.
- **Sphere–box:**
  1. Clamp the sphere's center into the box on each axis. This gives the closest point of the box to the center.
  2. They overlap if the distance from the center to that point is less than the radius.
  3. The **push-out** is the move along `center − closest` that makes the distance equal to the radius.
  4. If the center is inside the box (distance 0, so there is no direction), it leaves through the nearest face instead.

### The `"collision"` system
- **Every frame,** for each dynamic sphere and each solid collider:
  1. If they overlap, move the sphere by the push-out.
  2. Test the next solid with the moved position. In a corner, the second wall then sees the corrected position.
- **Applying the push:** the total push is in world space, and the entity's position is relative to its parent. So the push is multiplied by the inverse of the parent's matrix, with **w = 0** because it is a direction.
- **Sliding:** only the part of the move that goes *into* the wall is removed, so a character walking diagonally into a wall slides along it.
- **Order:** it runs **after** the character controller. The character may step into a wall during the move, but it never ends a frame (and is never drawn) inside one.

## The Character Controller
The `"character-controller"` system acts on each entity with a `Character Controller` component:
- **Turning:**
  - hold the left mouse button: the cursor is locked as in the free camera, and the mouse X movement changes the yaw;
  - or use the arrow keys.
  - Only the yaw changes, so the character stays upright.
- **Walking:** the front and right axes come from the yaw rotation `Ry(yaw)` applied to `(0, 0, −1)` and `(1, 0, 0)`:

  ```
  front = (−sin yaw, 0, −cos yaw)      right = (cos yaw, 0, −sin yaw)
  ```

  They stay in the ground plane. The WASD direction is the sum of these axes, **normalized**, so walking diagonally is not faster. It is then multiplied by speed × `delta_time`.
- **Bounds:** the position is clamped to `boundsMin` / `boundsMax` on X and Z.
- **Disabling:** when `enabled` is false (the game is over), the character is skipped and the cursor is released.

**The camera follows through the scene graph.** The camera entity is a **child** of the player in the scene file, at `(0, 2.6, 5.5)` pitched −15°. When the player moves or turns, the camera's world matrix `M_player · M_camera` moves and turns with it. No follow code is needed.

## The Game Rules (`"collect-game"`)
Configured in the scene file:

```jsonc
{ "type": "collect-game", "title": "Shape Hunt", "player": "player", "timeLimit": 90,
  "slotOnMaterial": "hud-on", "slotOffMaterial": "hud-off" }
```

Every frame:
1. **`R`** asks the application to reload the scene (see below).
2. **First frame:** count the entities with a `Collectible`. That count is the goal, so items can be added in the file without changing code.
3. **While playing:**
   1. Lower the timer.
   2. Test the player's sphere against each item's sphere. For each hit:
      - remove the item's `Collectible` tag, so it cannot be counted twice in the same frame;
      - `mark_for_removal(item)`: the world deletes it, with its shape and beam children, at the end of the frame;
      - add 1 to the collected count.
   3. All items collected → **Won**. Timer at 0 → **Lost**. Either one disables the player's controller.
4. **HUD:**
   - each `Progress Slot` with `index < collected` gets the "on" material, the others the "off" material (the `MeshRendererComponent`'s material pointer is swapped);
   - the `Timer Bar` entity's `scale.x` = `fullScaleX × time_left / timeLimit`.
5. **Title:** build the text, and call `glfwSetWindowTitle` only when it changed, about once a second.

### The HUD as part of the scene graph
The engine has no text or 2D drawing, so the HUD is made of ordinary 3D entities that are **children of the camera**, 1 unit in front of it. Their world matrix is `M_camera · M_hud`, so they stay at the same place on screen. Their materials use the pipeline state:
- `depthTesting.enabled: false`: they are drawn over everything, even a wall closer to the camera than the HUD;
- `transparent: true`: the renderer draws them in the last group, after the opaque objects and the sky, sorted far to near. The time bar's track is placed slightly behind the bar, so it is drawn first.

The time bar's pivot is at its **left end**: its mesh is a child centered at `x = 0.5` with width 1. Scaling the pivot on X shrinks the bar toward the left, instead of from both sides.

### Restart: `Application::request_reload()`
The system that asks for the restart is still running, and unloading the scene deletes all systems and entities, itself included. So the request only sets a flag. At the end of the frame, after `delete_marked_entities()`, the application:
1. unloads the scene;
2. loads it again from the same config;
3. resets `last_time`, so the loading time does not become a huge `delta_time` on the next frame.

This is the same idea as deferred entity removal.

## The Scene (`config/game.jsonc`)
- **Systems order:** `character-controller` → `movement` (spins the shapes) → `collision` → `collect-game`.
- **The map:**
  - a 60×60 ground;
  - 4 boundary walls;
  - 6 brick houses with roofs;
  - 7 trees: a cube trunk and a sphere of leaves you can walk under;
  - the brick tower from the Phase 2 demo.
- **An item:**

  ```
  item-N (Collectible, sphere Collider r = 0.9 at y = 1.2)
  ├── shape (Mesh Renderer star/heart/smiley, Movement: spins 120°/s)
  └── beam  (Mesh Renderer cube, "beam" material)
  ```

  The beam uses additive blending (`GL_ONE, GL_ONE`) with `depthMask: false`, so it glows and never hides anything.
- **The player:**

  ```
  player (Character Controller, dynamic sphere Collider)
  ├── body, head, visor (meshes)
  └── camera (Camera)
      └── hud
          ├── slot-0 … slot-9 (Progress Slot)
          ├── timer-track
          └── timer-bar (Timer Bar) └── timer-bar-fill
  ```
- **Renderer:** the sky and a vignette post-processing effect.

## How to Test
1. **The Phase 2 demo is unchanged.** `make run` shows the same scene as before, with the free camera.
2. **The game:** `make play`, then:
   1. Walk into a house or a wall: the character stops. Walk into it diagonally: it slides along.
   2. Walk under a tree: you pass under the leaves, but the trunk blocks you.
   3. Walk to an item: it disappears with its beam, one slot turns gold, and the title and console update.
   4. Collect all 10: `YOU WIN!`, and the controls freeze. Press `R`: a new game starts.
   5. Wait 90 s: `TIME'S UP!`.
3. **Screenshot:** `build\lab3.exe -c config/game.jsonc -f 60 -s shot.png` exits with 0.
4. **Removing the rules:** delete the `collect-game` entry from `systems`. You can still walk around, with no rules: the engine does not need the game.

---

## Q&A (Discussion Preparation)
**Q1. Is the engine still general-purpose with a game in it?**
Yes. The game's rules are in `game/`, which the engine never includes. The game registers its types from `main.cpp`. The new engine parts (colliders, collision, character controller, reload) are general features. The renderer was not changed, and the Phase 2 scenes run as before.

**Q2. How does the scene file create a game component the engine doesn't know?**
`main.cpp` calls `register_game_types()`, which stores a factory function for each name. When `create_component("Collectible")` does not find the name in the engine's own list, it looks in that map and calls the function.

**Q3. How do you detect collecting an item?**
Sphere–sphere overlap between the player's collider and the item's collider in world space: `|c₁ − c₂|² < (r₁ + r₂)²`.

**Q4. How does sphere–box work, and how do you get the push-out?**
1. Clamp the sphere center into the box: this gives the closest point.
2. If the distance to that point is less than the radius, they overlap.
3. Push the sphere away from the closest point by `radius − distance`.
4. If the center is inside the box, push it through the nearest face.

**Q5. Why does the character slide along walls instead of stopping?**
The push-out only removes the part of the move that goes into the wall, along the wall's normal. The part parallel to the wall stays.

**Q6. Why does the collision system run after the character controller?**
The controller moves the character, which may step into a wall. The collision system then pushes it out before the renderer draws, so it is never seen inside a wall.

**Q7. Why world-space AABBs for boxes?**
They are the simplest box test: compare intervals on each world axis. All the obstacles are unrotated, so the AABB is exact. For a rotated box it is the box around it, slightly bigger.

**Q8. How is the push converted for an entity that has a parent?**
The push is a world-space direction. The position is in the parent's space, so we multiply by `inverse(M_parent)` with w = 0, which ignores the translation.

**Q9. How does the camera follow the player?**
The camera is a child of the player in the scene graph. Its world matrix is `M_player · M_camera`, so it moves and turns with the player.

**Q10. How do you draw a HUD without text rendering?**
With 3D entities that are children of the camera, placed 1 unit in front of it. Their material disables depth testing, so they are drawn over everything. It is marked transparent, so they are drawn last.

**Q11. Why does the restart happen at the end of the frame?**
Reloading deletes every system and entity, including the system that asked for it, which is still running. A flag is handled after all systems are done, as with deferred entity removal.

**Q12. Why reset `last_time` after reloading?**
Loading the textures and shaders takes time. Without the reset, the next frame's `delta_time` would include it, and the timer would jump down.

**Q13. Why remove the `Collectible` tag before the entity is deleted?**
The entity is deleted only at the end of the frame. Removing the tag first makes sure the item cannot be counted again by another test in the same frame.

**Q14. Why does the beam use `GL_ONE, GL_ONE` and `depthMask: false`?**
Additive blending makes it glow and does not depend on the drawing order. It does not write depth, so the objects behind it still show and it never hides anything.

**Q15. What is still missing for Phase 3?**
Lighting:
- a light component;
- a lit material with albedo, specular, roughness, ambient occlusion and emission maps;
- multiple lights in the shaders and the renderer.

The game also needs a downloaded or modeled 3D model, instead of only generated meshes.
