// Unity build: the platform and drawing code are included here.
// Library headers come first, so the macros in core/base.h cannot rewrite them.
#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <stdio.h>


#include "core/game.h"
#include "sim/game_draw.cpp"

#define PHYSICS_DT (1.0 / 60.0)

int
main(void)
{
    local_persist game_state State;
    local_persist app_input Input;
    local_persist renderer Renderer;
    local_persist u8 FrameMemory[64 * 1024];
    arena FrameArena = MakeArena(FrameMemory, sizeof(FrameMemory));
    platform Platform = {};

    int ExitCode = 1;
    if(PlatformOpen(&Platform, "Bouncy", 800, 600) && InitializeRenderer(&Renderer))
    {
        ExitCode = 0;
        InitializeGame(&State);

        const char *Names[Milestone_Count] =
        {
            "1 spring", "2 ponytail", "3 gravity and sphere", "4 3D chain",
        };

        f64 Accumulator = 0.0;
        for(;;)
        {
            ArenaClear(&FrameArena);

            // The playground keeps its shape when the window changes size.
            viewport View = PlatformViewport(&Platform, HALF_WIDTH / HALF_HEIGHT);
            PlatformProcessInput(&Platform, &Input, View);
            if(Input.QuitRequested || WasPressed(Input.Keys[Key_Escape]))
            {
                break;
            }
            HandleInput(&State, &Input);

            Accumulator += PlatformFrameTime(&Platform);
            while(Accumulator >= PHYSICS_DT)
            {
                StepGame(&State, PHYSICS_DT);
                Accumulator -= PHYSICS_DT;
            }

            DrawGame(&Renderer, &State, View, &FrameArena);

            char Title[160];
            snprintf(Title, sizeof(Title),
                     "Bouncy | %s | damping %.1f | 1-4 milestone, Up/Down damping, R reset, Esc quits",
                     Names[State.Milestone], GetDamping(&State));
            PlatformSetTitle(&Platform, Title);

            SDL_GL_SwapWindow(Platform.Window);
        }
    }

    PlatformClose(&Platform);
    return ExitCode;
}
