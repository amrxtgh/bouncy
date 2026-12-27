# Architecture

Bouncy is a set of small real-time physics programs in C++23, using SDL3 and OpenGL 3.3.
This file explains how the code is laid out, how to read it for the first time, and how
the particle sandbox works.

`misc.md` holds the long-term plan (jiggle physics on a rigged character).

| Program | Entry point | Run with | Status |
|---|---|---|---|
| Physics on primitives (spring, chain, sphere) | `main.cpp` | `make run` | built |
| Rotation lab (matrix vs quaternion) | `lab_main.cpp` | `make lab` | built |
| Particle sandbox | `sandbox_main.cpp` | `make sandbox` | built |

## 1. The one rule

```
main.cpp / lab_main.cpp / sandbox_main.cpp  ──>  sim/  ──>  core/
```

- `core/` is the simulation: math, physics, collision and the state of each program. It
  knows nothing about windows, keys, cameras, colors or drawing, so it runs in a terminal.
- `sim/` is everything you see and touch. It reads input, calls functions in `core/`,
  and draws the result.
- The entry points connect the two and own the main loop.

`sim/` uses `core/`, never the other way round. If `core/` would need a key, a camera or a
color, the code belongs in `sim/`.

## 2. Files

```
core/
  utils/       types.h (number types, small helpers), arena.h, random.h,
               timestep.h (how many fixed steps a frame is worth)
  math/        vec3.h, mat3.h, mat4.h, quat.h; math.h includes all four
  physics/     spring.h, particle.h (Verlet), chain.h,
               body.h, forces.h, integrator.h (sandbox particles)
  collision/   sphere.h, box.h, bodies.h
  scenes/      the state and rules of each program:
               game.h, lab.h, sandbox.h
sim/
  platform/    window.cpp (window, GL context, events, timer), input.h (keys, mouse)
  render/      lines.cpp, text.cpp, gl.h (colors, shaders), viewport.h,
               camera.h, shapes.h (line lists: cube, grid, arrow)
  common/      hud_controls.cpp (H, -, = in every program)
  game/        controls.cpp, draw.cpp, panel.cpp
  lab/         controls.cpp, draw.cpp, panel.cpp
  sandbox/     controls.cpp, draw.cpp, panel.cpp, view.h (selection, arrows, trails)
tests/         one program per test_<topic>.cpp; check.h has shared helpers
glad-build/    generated OpenGL loader; you never need to edit or read it
```

Each program's folder in `sim/` has the same three jobs:

| File | Job | May change |
|---|---|---|
| `controls.cpp` | turn input into calls on `core/` | the simulation state |
| `draw.cpp` | draw the scene | nothing |
| `panel.cpp` | print the numbers | nothing |

## 3. How to approach the codebase (start here if you are new)

### Step 1: run it before reading it

```sh
make run     # keys 1-4 pick a demo, move the mouse, Up/Down damping, H hides the math
make lab     # X/Y/Z rotate, M/Q switch representation, Space spins
make sandbox # particles; the keys are listed on screen
make test    # should print "passed" for every test
```

Play until you can say what each program does. It is much easier to read code when you
already know what it is supposed to do.

### Step 2: read in this order

1. `core/physics/spring.h`. The smallest complete piece of physics: force, then
   velocity, then position.
2. `core/physics/particle.h`, then `chain.h`. A second way to move things (Verlet),
   then constraints.
3. `core/utils/types.h` and `arena.h`. Types like `f64`, the word `internal`, the arena.
4. `core/scenes/game.h`, then `sim/game/controls.cpp`. A state struct and a step function,
   then the keys that change it.
5. `main.cpp`. The loop that calls them.
6. `sim/game/draw.cpp`, then `sim/render/lines.cpp`. How numbers become pixels.
7. `sim/platform/window.cpp`, `sim/render/text.cpp` and `core/math/`, when you need them.

You do not need to understand OpenGL to work on the physics.

### Step 3: follow one frame

In `main.cpp`, each pass of the loop does this:

```
PlatformProcessInput   read keyboard and mouse into app_input
HandleInput            react to keys (change demo, damping, reset)
while accumulator >= dt:
    StepGame           advance the physics by exactly 1/60 s
DrawGame               draw the current state
DrawGameMath           draw the equations on top
SDL_GL_SwapWindow      show the frame
```

The `while` loop is the most important idea here. The screen may refresh at 60 Hz or
144 Hz, but the physics always advances in steps of the same size, so it behaves the
same on every machine.

### Step 4: make a small change

Try these one at a time, rebuilding after each:

1. In `InitializeGame` (`core/scenes/game.h`), change `Spring.Stiffness` from `80.0` to `300.0`.
2. In `ResetMilestone`, change the gravity `-9.81` to `-1.6` (the Moon) and press `3`.
3. In `sim/game/draw.cpp`, change the color of the chain.

Then run `make test`. If a test fails, read it: the tests show how each function is
meant to be used.

### How the code is written

The style is "Handmade Hero": plain C-like code.

- Data is plain structs. Behaviour is free functions that take a pointer to the struct.
  There are no classes, inheritance, STL containers or exceptions.
- Memory is fixed-size arrays or an **arena**: one block you push onto and clear all at
  once. There is no `new` or `delete`.
- Each program is a **unity build**: the entry point `#include`s the `.cpp` files, so one
  compiler run sees the whole program.
- `P` is a position, `dP` a velocity, `ddP` an acceleration.
- `internal` means `static` (private to the program). Because it is a macro, include
  library headers **before** `core/utils/types.h`, or they will fail to compile.
- Matrices are `E[Row][Col]`. `ToColumnMajor` converts them for OpenGL.

## 4. Particle sandbox

A 3D box where you spawn particles, push them around and watch how they move.

### Reading order

1. `core/physics/body.h` and `forces.h`: what a particle is and what pushes it.
2. `core/physics/integrator.h`: four ways to get from one step to the next.
3. `core/collision/box.h` and `bodies.h`: bouncing.
4. `core/scenes/sandbox.h`: spawn, kick, reset and `StepSandbox`.
5. `sim/sandbox/controls.cpp`: the keys, and `RunSandbox`, which decides how many steps to run.
6. `sandbox_main.cpp`, then `sim/sandbox/draw.cpp`.

### One physics step (`StepSandbox`)

1. Each body is moved by `IntegrateBody`, which uses `acceleration = total force / mass`.
2. Bodies that overlap are pushed apart and exchange momentum.
3. Every body is bounced back inside the box. This is last, so nothing ends outside.
4. Accelerations are recomputed for the arrows.

A slow impact (under three steps' worth of gravity) stops instead of bouncing, so that
particles can lie still on the floor.

### Pause and step

While paused, no time is added to the accumulator. `N` calls `StepSandbox` exactly once
with the same `dt` as normal running, so stepping gives the same numbers as playing.

### Comparing integrators (`C`)

Four bodies start from the same state, one per method, held by a spring force with no box
and no collisions. Each leaves a trail, and the panel shows its total energy, which should
stay at 12.

| Color | Method | What you see |
|---|---|---|
| orange | explicit Euler | gains energy and spirals outward |
| yellow | semi-implicit Euler | wobbles around the right value |
| cyan | velocity Verlet | very close |
| violet | RK4 | practically exact |

Under gravity alone, velocity Verlet and RK4 are exact, so there is little to compare.

### Controls

| Key | Action |
|---|---|
| Space | pause or resume |
| N | single step while paused |
| R | reset |
| F / B | spawn one / spawn 20 (up to 256) |
| K | kick all bodies |
| Tab | select the next body |
| `[` / `]` | halve or double the selected body's mass |
| `,` / `.` | less or more bounce |
| G, 1 / 2 | gravity on/off, weaker / stronger |
| W / D / A | wind, drag, attractor |
| P | collisions between bodies |
| I | next integrator |
| C | comparison mode |
| V | show or hide arrows |
| Arrow keys | orbit the camera |
| H, `-`, `=` | panel and text size |

Green arrows are velocity and red arrows are acceleration. The red arrow shows the
acceleration from the forces, so a particle resting on the floor still shows gravity:
the floor's push is not one of the forces.

### Ideas for your own changes

- A new force: add fields to `forces` and a line to `TotalForce` (and to `Energy` if it
  stores energy), then a key in `sim/sandbox/controls.cpp`.
- A new integrator: add it to the `integrator` enum, `IntegratorName`, the `switch` in
  `IntegrateBody`, and a color in `sim/sandbox/draw.cpp` and `panel.cpp`.

### Limits

- Particles are drawn as flat squares. Round spheres need a new shader.
- Collisions check every pair, which is fine for 256 bodies but would not be for many more.
- In a tall stack, particles can overlap slightly, because each pair is resolved once per step.

## 5. Checking your work

```sh
make -j all build/rotation_lab build/particle_sandbox   # all three, without warnings
make test
```

Tests cover `core/` and the parts of `sim/` that need no window (controls, camera,
shapes). Anything that draws has to be checked by running the program and looking at it.
