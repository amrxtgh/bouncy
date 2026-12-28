# Bouncy: jiggle physics notes

Real-time jiggle physics (hair, tails, chest, skirts) on a rigged character. C-style C++ (compiled with `-std=c++11`), SDL3 + glad, OpenGL 3.3 core.

Order: physics on primitives first, skinning second. A jiggle bug on a mesh is hard to see. A bug on a dot is obvious.

## Architecture

Three parts, with one direction of dependency: `main.cpp` → `sim/` → `core/`.

- `core/`: math and physics. C-style C++, plain structs and free functions. Never includes SDL, glad, or any GL header. Runs and tests from the terminal.
- `sim/`: everything that touches the screen. Owns the SDL3 window, input, OpenGL context, shaders, buffers, and draw calls. Takes data from `core/` and draws it.
- `main.cpp`: creates the window and renderer, runs the fixed-timestep loop, and passes input from `sim/` to `core/`.

Folder layout and how to read the code: see `ARCHITECTURE.md`.

Build and run:

- Build the game: `make` (it uses all cores), then run `./build/bouncy` (or just `make run`).
- Load a rigged character: `make character`, or `make character MODEL=path/to/model.vrm`. Needs Assimp (`sudo pacman -S assimp`).
- Build and run the tests: `make test`.
- Run one test: `make build/test_mat3 && ./build/test_mat3`.
- Optimized build: add `RELEASE=1`, as in `make RELEASE=1 character`. It goes into `build/release`.
- Clean: `make clean`.

Rules:

- `core/` never includes anything from `sim/`, SDL, glad or GL, and knows nothing about keys, cameras or colors.
- `sim/` is the only place with SDL or GL calls.
- All math is in `core/math/`: plain structs and free functions.
- Each `test_<topic>.cpp` is its own executable and needs no window.
- Add folders when a phase needs them (`rigid/`, for example). Don't create empty ones.

## Phase 0: window and triangle (done)

- SDL3 window with an OpenGL 3.3 core context (`sim/platform/window.cpp`)
- glad loader, using `SDL_GL_GetProcAddress` (`sim/platform/window.cpp`)
- shader pipeline (`sim/render/lines.cpp`)
- main loop in `main.cpp`

## Phase 1: physics on primitives

Layout:

- `core/`: spring, verlet particle, chain, sphere collider.
- `sim/`: debug drawing of points and lines from `core/` state, and mouse input for the anchor.
- `main.cpp`: fixed-timestep loop (1/60 s accumulator). Each frame: poll events, step `core/`, draw.

Milestones:

1. **1D spring.** One point follows a mouse-controlled anchor. Damping is adjustable. Draw with `GL_POINTS`.
2. **Verlet chain.** 10 to 20 points with distance constraints to their parent. Draw with `GL_LINE_STRIP`. This is the ponytail.
3. **Gravity and sphere collider.** Push points out of the sphere.
4. **3D chain.** Same code with `vec3`, anchored to a moving point.

Notes:

- Keep the physics in `core/`, so each milestone can be tested without a window.
- Physics advances in fixed steps, not once per rendered frame.

Run with `make run`. The mouse moves the anchor, keys 1-4 pick the milestone, Up/Down change damping, R resets, H hides the math, -/= resize its text, Esc quits. The rotation lab is now `make lab`.

Code style is C-like C++: plain structs and free functions, fixed-size arrays and arenas, no classes, STL containers or exceptions, and each program is a unity build (plus the Assimp importer). Include library headers before `core/utils/types.h`, because its `internal` macro breaks them.

## Phase 2: assets and skinning (done)

- Assimp: import models into plain data structures in `core/`, with no GL.
- Mesh data: vertices, UVs, normals, bone indices, skin weights.
- Skeleton: bone hierarchy (parent indices, rest transforms).
- `sim/`: upload the mesh to the GPU and run linear blend skinning in the vertex shader. Pass bone matrices as uniforms. Each vertex has bone indices and weights.
- Milestone: rest/idle pose skinned correctly. This is the hardest part, harder than the physics, so get it right before adding dynamics.

As built:

- `core/assets/import.cpp` (Assimp, compiled on its own), `model.h` (plain data), `core/animation/skeleton.h`. Every node of the file becomes a bone, parents first.
- `sim/render/skinned.cpp` does the skinning. The bone matrices are in a uniform buffer, one set per mesh, because plain uniforms only promise room for 64 of them.
- `core/animation/constraints.h` reads `VRMC_node_constraint`. Not in the original plan, but sleeves and twist bones stay behind in the T-pose without it.
- The idle pose and the other motions are computed in `core/animation/motion.h`. VRM files hold no clips.
- The default model is an official VRM sample by pixiv Inc., downloaded by `make character`. `tools/make_demo_model.cpp` generates a second one for the tests, so they need no download.

## Phase 3: physics on bones (done)

- The physics lives in `core/` and works on bone transforms.
- Per-bone jiggle, one of two approaches:
  - **Mass-spring-damper:** a virtual point mass attached to the top of the bone, connected to the bone's true position.
  - **Verlet chain (preferred):** each jiggle bone is a particle with a distance constraint to its parent. Simpler and more stable than spring-mass. Used a lot for hair and cloth (Thomas Jakobsen, "Advanced Character Physics").
- Target position: computed from the skeletal animation.
- Forces: spring pulling toward the target, damping, gravity, and inertia from the parent bone's velocity.
- Integration: semi-implicit Euler or Verlet.
- Output: `core/` returns the simulated bone transforms. `sim/` applies them as an offset on top of the animated pose before skinning, not as a replacement.

As built (`core/physics/jiggle.h`):

- The Verlet approach. Each joint's tip is a particle at a fixed distance from the joint. One pass from parent to child is enough, because a parent never moves for its child, so the lengths are exact.
- The spring is a constant pull along the animated direction, as in VRM. `k * (target - p)` overshoots on short bones.
- The same numbers as the reference algorithm in the VRM specification; `tests/test_jiggle.cpp` compares the two.
- Colliders are spheres and capsules, attached to the animated pose.

## Tuning

All four can be changed while running (Tab, `[`, `]`). They apply on top of the values in the file.

- Stiffness and damping.
- Max angle/displacement clamp, so bones don't fly off.
- How much of the parent bone's angular velocity is inherited.
- Most of the feel comes from clamping and damping.

## Notes

- Chest, hair, and skirts all use the same chain code.
- VRM (glTF-based anime format): VRM 1.0 stores spring-bone parameters (`stiffness`, `gravityPower`, `dragForce`, `hitRadius`) in the `VRMC_springBone` extension. Read those instead of guessing. Assimp skips the extension, so `core/assets/vrm.h` parses the JSON.
- VRM gives its forces per frame. They are read as 60 frames per second and stored per second.
- VRM 0.x files load, but nothing jiggles: they store their springs in another place (`VRM.secondaryAnimation`).
