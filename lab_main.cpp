// The rotation lab. Unity build, like main.cpp.
// Library headers come first, so the macros in core/base.h cannot rewrite them.
#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <stdio.h>


#include "core/lab.h"
#include "sim/lab_draw.cpp"

int
main(void)
{
    local_persist lab_state Lab;
    local_persist app_input Input;
    local_persist renderer Renderer;
    local_persist u8 Memory[64 * 1024];
    arena Arena = MakeArena(Memory, sizeof(Memory));
    platform Platform = {};

    int ExitCode = 1;
    if(PlatformOpen(&Platform, "Rotation lab", 800, 600) && InitializeRenderer(&Renderer))
    {
        ExitCode = 0;
        InitializeLab(&Lab);
        lab_geometry Geometry = MakeLabGeometry(&Arena);

        camera Camera = {};
        Camera.Eye = {4.0, 3.0, 6.0};
        Camera.Up = {0.0, 1.0, 0.0};
        Camera.FovY = Radians(45.0);
        Camera.Near = 0.1;
        Camera.Far = 100.0;

        for(;;)
        {
            viewport View = PlatformViewport(&Platform, 0.0);
            PlatformProcessInput(&Platform, &Input, View);
            if(Input.QuitRequested || WasPressed(Input.Keys[Key_Escape]))
            {
                break;
            }

            UpdateLab(&Lab, &Input, PlatformFrameTime(&Platform));

            Camera.Aspect = (f64)View.Width / (f64)View.Height;
            DrawLab(&Renderer, &Geometry, &Lab, Camera, View);

            char Title[160];
            snprintf(Title, sizeof(Title),
                     "Rotation lab | %s | error %.2e | spin %s | arrow %s | Esc quits",
                     (Lab.Mode == Rotation_Matrix) ? "Matrix" : "Quaternion",
                     RotationError(&Lab),
                     Lab.Spinning ? "on" : "off",
                     Lab.ArrowHidden ? "off" : "on");
            PlatformSetTitle(&Platform, Title);

            SDL_GL_SwapWindow(Platform.Window);
        }
    }

    PlatformClose(&Platform);
    return ExitCode;
}
