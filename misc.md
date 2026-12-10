# Bouncy: jiggle physics notes

Real-time jiggle physics (hair, tails, chest, skirts) on a rigged character. C++23, GLFW + glad, GL 3.3 core.

Order: physics on primitives first, skinning second. A jiggle bug on a mesh is hard to see. A bug on a dot is obvious.

## Phase 0: window and triangle (done)

- GLFW + glad context and window creation
- basic shader pipeline
- hello triangle (`main.cpp`)

## Phase 1: physics on primitives

Layout:

- `sim/`: plain C++, no GL includes. Spring, verlet particle, chain, sphere collider.
- `debug_draw`: draws points and lines from sim state.
- `main.cpp`: GLFW window, input, fixed timestep (1/60 s accumulator).

Milestones:

1. **1D spring.** One point follows a mouse-controlled anchor. Damping is adjustable. Draw with `GL_POINTS`.
2. **Verlet chain.** 10 to 20 points with distance constraints to their parent. Draw with `GL_LINE_STRIP`. This is the ponytail.
3. **Gravity and sphere collider.** Push points out of the sphere.
4. **3D chain.** Same code with `vec3`, anchored to a moving point.

Notes:

- Keep `sim/` pure C++ so it can be tested without a window.

## Phase 2: assets and skinning

- Assimp: import models and assets.
- Mesh data: vertices, UVs, normals, bone indices, skin weights.
- Skeleton: bone hierarchy (parent indices, rest transforms).
- Linear blend skinning in the vertex shader. Pass bone matrices as uniforms. Each vertex has bone indices and weights.
- Milestone: rest/idle pose skinned correctly. This is the hardest part, harder than the physics, so get it right before adding dynamics.

## Phase 3: physics on bones

- Per-bone jiggle, one of two approaches:
  - **Mass-spring-damper:** a virtual point mass attached to the top of the bone, connected to the bone's true position.
  - **Verlet chain (preferred):** each jiggle bone is a particle with a distance constraint to its parent. Simpler and more stable than spring-mass. Used a lot for hair and cloth (Thomas Jakobsen, "Advanced Character Physics").
- Target position: computed from the skeletal animation.
- Forces: spring pulling toward the target, damping, gravity, and inertia from the parent bone's velocity.
- Integration: semi-implicit Euler or Verlet.
- Output: feed the simulated result into the bone's local rotation/translation before skinning. Apply it as an offset on top of the animated pose, not as a replacement.

## Tuning

- Stiffness and damping.
- Max angle/displacement clamp, so bones don't fly off.
- How much of the parent bone's angular velocity is inherited.
- Most of the feel comes from clamping and damping.

## Notes

- Chest, hair, and skirts all use the same chain code.
- VRM (glTF-based anime format): VRM 1.0 stores spring-bone parameters (`stiffness`, `gravityPower`, `dragForce`, `hitRadius`) in the `VRMC_springBone` extension. Read those instead of guessing. Assimp may skip the extension, so parse the JSON yourself.

## Math foundation: sim/math (before Phase 1)

Folder layout:

```
bouncy/
├── main.cpp              window and app loop (only file that joins sim/ and GL)
├── build.sh              builds the game
├── compile_flags.txt     editor include paths
├── misc.md               plan notes
├── glad-build/           existing glad files
├── sim/                  physics engine, no GL includes
│   └── math/
│       ├── math_util.h   epsilon comparison, pi, degree/radian helpers
│       ├── vec3.h
│       ├── mat3.h
│       └── quat.h
├── tests/
│   ├── check.h           CHECK macro that counts failures
│   ├── test_vec3.cpp
│   ├── test_mat3.cpp
│   ├── test_quat.cpp
│   ├── test_cross_check.cpp
│   └── run_tests.sh      builds and runs each test file
└── build/                test binaries (git-ignored)
```

Rules:

- Header-only math: one `.h` per type, no `.cpp` yet. Include as `"sim/math/vec3.h"`.
- `sim/` never includes glad or GLFW, so the physics runs from the terminal.
- Tests mirror the source: `test_<name>.cpp` per header. Tests stay out of `sim/`.
- One executable per test file, since each has its own `main()`. `run_tests.sh` compiles each with `-std=c++23 -Wall -Wextra -I.`, runs it, and fails on a nonzero exit code.
- Add folders when a phase needs them (`integrators/`, `forces/`, `collision/`, `rigid/`). Don't create empty ones.
- Add `-I.` to `compile_flags.txt` so the editor resolves `sim/` includes.
- Add `build/` to `.gitignore`.




