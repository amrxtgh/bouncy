# Bouncy

Jiggle physics from scratch: hair, tails, ears and skirts that swing when a character moves.
Written in C-style C++ (plain structs, free functions, arenas and unity builds) with SDL3
and OpenGL, without a game engine or a physics library.

![A fox hopping, turning and being dragged around, next to the bones that move it](docs/media/character.gif)

On the left is what you see. On the right is the same moment without the mesh: green is where
the animation wants each bone, white is where the physics has put it (yellow for the
ponytail), and blue is what the bones bump into.

**[Watch the full video](docs/media/bouncy.mp4)** (43 seconds, all four programs)

## Try it

You need `g++` (the code is plain C++11), `make`, `pkg-config`, SDL3 (3.4 or newer) and Assimp.
On Arch:

```sh
sudo pacman -S base-devel sdl3 assimp
git clone https://github.com/amrxtgh/bouncy.git
cd bouncy
make character
```

The first run downloads an anime character (11 MB). Grab it with the mouse, shake it, let go.
Press `4` to make it turn, `V` to see the bones and `P` to switch the physics off and on. The
other keys are listed on screen.

Building everything, tests included, takes about a second on an 8-thread machine. That is an
unoptimized build, which is still plenty fast to run. Add `RELEASE=1` to any `make` command for
an optimized one.

So far it has only been built and run on Arch Linux.

## Four small programs

It started with a dot on a spring and grew from there. A bug on a dot is obvious. The same bug
on a character is just "the hair looks weird". Each step is still here to play with:

| | |
|---|---|
| ![A chain swinging and draping over a sphere](docs/media/chain.gif) | **`make run`**<br>A spring, then a chain, then gravity and a ball to drape it over. The mouse moves the red end, keys `1` to `4` pick the demo. |
| ![Particles bouncing in a box, with arrows for velocity and acceleration](docs/media/sandbox.gif) | **`make sandbox`**<br>Particles in a box. Kick them, add wind, change their mass, or press `C` to watch four ways of doing the same maths drift apart. |
| ![Long hair swinging as a character turns and is dragged](docs/media/hair.gif) | **`make character`**<br>The chain again, this time moving the bones of a rigged model. |

The fourth is `make lab`, a cube for comparing rotation matrices with quaternions.

## Use your own character

```sh
make character MODEL=path/to/model.vrm
make character MODEL=build/demo.vrm        # the fox from the top of the page
```

It reads VRM 1.0, the format many anime avatars use, and takes the settings for what should
swing from the file. Older VRM 0.x files and other formats such as glTF and FBX open too, but
nothing swings in them yet.

If the movement feels wrong, change it while it runs: `Tab` picks a setting, `[` and `]` turn
it down or up, and `D` puts everything back.

## How it works

Every swinging bone has a point at its tip. Sixty times a second, that point:

1. keeps most of the speed it had,
2. gets pulled toward where the animation wants it, and down by gravity,
3. is pushed out of anything it ran into,
4. goes back to its proper distance from the bone.

Then the bone turns to face the point, and the next bone starts where this one ended. That is
about all there is to it. The code is `StepJoint` in
[`core/physics/jiggle.h`](core/physics/jiggle.h), and a test checks it against the algorithm in
the VRM specification.

## Reading the code

[`ARCHITECTURE.md`](ARCHITECTURE.md) has a reading order for newcomers and explains each
program. In short, `core/` is the maths and physics and knows nothing about the screen, and
`sim/` does the drawing and input.

`make test` runs the tests. They don't open a window.

## Credits

- The long-haired character is `VRM1_Constraint_Twist_Sample`, (c) 2022 pixiv Inc.
- Seed-san, the other model you can download (`MODEL=models/seed-san.vrm`), is by
  VirtualCast, Inc.

Both come from the [VRM specification samples](https://github.com/vrm-c/vrm-specification/tree/master/samples)
and are under the [VRM Public License 1.0](https://vrm.dev/licenses/1.0/). The fox is generated
by [`tools/make_demo_model.cpp`](tools/make_demo_model.cpp).
