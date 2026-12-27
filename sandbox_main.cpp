// The particle sandbox. Unity build, like main.cpp.
// Library headers come first, so the macros in core/utils/types.h cannot rewrite them.
#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <stdio.h>

#include "core/scenes/sandbox.h"
#include "core/utils/arena.h"
#include "sim/common/hud_controls.cpp"
#include "sim/platform/window.cpp"
#include "sim/sandbox/controls.cpp"
#include "sim/sandbox/draw.cpp"
#include "sim/sandbox/panel.cpp"

int
main(void)
{
    local_persist sandbox_state State;
    local_persist sandbox_view Shown;
    local_persist app_input Input;
    local_persist renderer Renderer;
    local_persist text_renderer Text;
    b32 HideMath = false;
    // Room for the grid, the box and two arrows for every body.
    local_persist u8 FrameMemory[256 * 1024];
    arena FrameArena = MakeArena(FrameMemory, sizeof(FrameMemory));
    platform Platform = {};

    int ExitCode = 1;
    if(PlatformOpen(&Platform, "Particle sandbox", 1024, 720) && InitializeRenderer(&Renderer))
    {
        ExitCode = 0;
        InitializeText(&Text);
        InitializeSandbox(&State);
        Shown.ShowArrows = true;

        orbit Orbit = {Radians(30.0), Radians(20.0), 14.0, {0.0, 3.0, 0.0}};
        f64 Accumulator = 0.0;
        for(;;)
        {
            ArenaClear(&FrameArena);

            viewport View = PlatformViewport(&Platform, 0.0);
            PlatformProcessInput(&Platform, &Input, View);
            if(Input.QuitRequested || WasPressed(Input.Keys[Key_Escape]))
            {
                break;
            }
            HandleSandboxInput(&State, &Shown, &Input);
            HandlePanelKeys(&Text, &HideMath, &Input);

            f64 FrameTime = PlatformFrameTime(&Platform);
            UpdateOrbit(&Orbit, &Input, FrameTime);
            RunSandbox(&State, &Shown, &Input, &Accumulator, FrameTime);

            DrawSandbox(&Renderer, &State, &Shown, &Orbit, View, &FrameArena);
            if(!HideMath)
            {
                DrawSandboxMath(&Text, &State, &Shown, View);
            }

            PlatformSetTitle(&Platform, State.Compare ? "Particle sandbox | comparison" : "Particle sandbox");
            SDL_GL_SwapWindow(Platform.Window);
        }
    }

    PlatformClose(&Platform);
    return ExitCode;
}
