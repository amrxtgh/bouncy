# Bouncy: jiggle physics notes

Real-time jiggle physics (hair, tails, chest, skirts) on a rigged character. C++23, SDL3 + glad, OpenGL 3.3 core.

Order: physics on primitives first, skinning second. A jiggle bug on a mesh is hard to see. A bug on a dot is obvious.

## Architecture

Three parts, with one direction of dependency: `main.cpp` → `sim/` → `core/`.

- `core/`: math and physics. Plain C++. Never includes SDL, glad, or any GL header. Runs and tests from the terminal.
- `sim/`: everything that touches the screen. Owns the SDL3 window, input, OpenGL context, shaders, buffers, and draw calls. Takes data from `core/` and draws it.
- `main.cpp`: creates the window and renderer, runs the fixed-timestep loop, and passes input from `sim/` to `core/`.

Folder layout:

```
bouncy/
├── Makefile
├── .clangd               editor settings (explicit compiler flags)
├── main.cpp              wires sim/ and core/ into the main loop
├── misc.md               plan notes
├── glad-build/           glad loader sources (generated)
├── core/                 pure C++: math and physics, no SDL / GL / glad
│   └── math/
│       ├── math_utils.h
│       ├── vec3.h
│       ├── mat3.h
│       └── quat.h
├── sim/                  SDL3 window, input, OpenGL rendering
│   ├── window.h / .cpp
│   └── renderer.h / .cpp
├── tests/
│   ├── check.h           empty for now; tests use assert
│   ├── test_vec3.cpp
│   ├── test_mat3.cpp
│   └── test_quat.cpp
└── build/                Make output (git-ignored)
```

Build and run:

- Build the game: `make -j`, then run `./build/bouncy` (or just `make run`).
- Build and run the tests: `make test`.
- Run one test: `make build/test_mat3 && ./build/test_mat3`.
- Clean: `make clean`.

Rules:

- `core/` never includes SDL, glad, or GL. Check with `grep -rn "SDL\|glad\|GL" core/`, which should print nothing.
- `sim/` is the only place with SDL or GL calls.
- Header-only math for now: one `.h` per type. Include as `"core/math/vec3.h"`.
- Tests mirror `core/`: one `test_<name>.cpp` per header, each built as its own executable and linked against `core` only.
- Add folders when a phase needs them (`integrators/`, `forces/`, `collision/`, `rigid/`). Don't create empty ones.

## Phase 0: window and triangle (done)

- SDL3 window with an OpenGL 3.3 core context (`sim/window`)
- glad loader, using `SDL_GL_GetProcAddress` (`sim/window`)
- triangle and shader pipeline (`sim/renderer`)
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

Run with `make run`. The mouse moves the anchor, keys 1-4 pick the milestone, Up/Down change damping, R resets, Esc quits. The rotation lab is now `make lab`.

Code style for this phase is Handmade Hero: plain structs and free functions, fixed-size arrays, no STL containers or exceptions, and `main.cpp` includes the `sim/` files it needs (unity build).

## Phase 2: assets and skinning

- Assimp: import models into plain data structures in `core/`, with no GL.
- Mesh data: vertices, UVs, normals, bone indices, skin weights.
- Skeleton: bone hierarchy (parent indices, rest transforms).
- `sim/`: upload the mesh to the GPU and run linear blend skinning in the vertex shader. Pass bone matrices as uniforms. Each vertex has bone indices and weights.
- Milestone: rest/idle pose skinned correctly. This is the hardest part, harder than the physics, so get it right before adding dynamics.

## Phase 3: physics on bones

- The physics lives in `core/` and works on bone transforms.
- Per-bone jiggle, one of two approaches:
  - **Mass-spring-damper:** a virtual point mass attached to the top of the bone, connected to the bone's true position.
  - **Verlet chain (preferred):** each jiggle bone is a particle with a distance constraint to its parent. Simpler and more stable than spring-mass. Used a lot for hair and cloth (Thomas Jakobsen, "Advanced Character Physics").
- Target position: computed from the skeletal animation.
- Forces: spring pulling toward the target, damping, gravity, and inertia from the parent bone's velocity.
- Integration: semi-implicit Euler or Verlet.
- Output: `core/` returns the simulated bone transforms. `sim/` applies them as an offset on top of the animated pose before skinning, not as a replacement.

## Tuning

- Stiffness and damping.
- Max angle/displacement clamp, so bones don't fly off.
- How much of the parent bone's angular velocity is inherited.
- Most of the feel comes from clamping and damping.

## Notes

- Chest, hair, and skirts all use the same chain code.
- VRM (glTF-based anime format): VRM 1.0 stores spring-bone parameters (`stiffness`, `gravityPower`, `dragForce`, `hitRadius`) in the `VRMC_springBone` extension. Read those instead of guessing. Assimp may skip the extension, so parse the JSON yourself.
