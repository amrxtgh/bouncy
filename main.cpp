// Unity build: the platform and drawing code are included here.
// Library headers come first, so the macros in core/base.h cannot rewrite them.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include <math.h>
#include <stdio.h>

#include "core/math/mat4.h"

#include "core/game.h"
#include "sim/gl_debug_draw.cpp"
#include "sim/sdl_platform.cpp"

#define PHYSICS_DT (1.0 / 60.0)
// After a stall, drop time instead of running a long burst of steps.
#define MAX_FRAME_TIME 0.25

int
main(void)
{
    local_persist game_state State;
    local_persist game_input Input;
    local_persist debug_draw Draw;
    platform Platform = {};

    int ExitCode = 1;
    if(PlatformOpen(&Platform, "Bouncy", 800, 600) && InitializeDebugDraw(&Draw))
    {
        ExitCode = 0;
        InitializeGame(&State);

        const char *Names[Milestone_Count] =
        {
            "1 spring", "2 ponytail", "3 gravity and sphere", "4 3D chain",
        };

        Real Accumulator = 0.0;
        for(;;)
        {
            PlatformProcessInput(&Platform, &Input);
            if(WasPressed(Input.Quit))
            {
                break;
            }
            HandleInput(&State, &Input);

            Accumulator += Minimum(PlatformFrameTime(&Platform), MAX_FRAME_TIME);
            while(Accumulator >= PHYSICS_DT)
            {
                StepGame(&State, PHYSICS_DT);
                Accumulator -= PHYSICS_DT;
            }

            DrawGame(&Draw, &State);

            char Title[160];
            snprintf(Title, sizeof(Title),
                     "Bouncy | %s | damping %.1f | 1-4 milestone, Up/Down damping, R reset, Esc quits",
                     Names[State.Milestone], GetDamping(&State));
            SDL_SetWindowTitle(Platform.Window, Title);

            SDL_GL_SwapWindow(Platform.Window);
        }
    }

    PlatformClose(&Platform);
    return ExitCode;
}
