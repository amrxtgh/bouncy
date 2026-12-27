// The rotation lab. Unity build, like main.cpp.
// Library headers come first, so the macros in core/utils/types.h cannot rewrite them.
#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <stdio.h>


#include "core/scenes/lab.h"
#include "core/utils/arena.h"
#include "sim/common/hud_controls.cpp"
#include "sim/lab/controls.cpp"
#include "sim/lab/draw.cpp"
#include "sim/lab/panel.cpp"
#include "sim/platform/window.cpp"

int
main(void)
{
    local_persist lab_state Lab;
    lab_view Shown = {};
    local_persist app_input Input;
    local_persist renderer Renderer;
    local_persist text_renderer Text;
    b32 HideMath = false;
    local_persist u8 Memory[64 * 1024];
    arena Arena = MakeArena(Memory, sizeof(Memory));
    platform Platform = {};

    int ExitCode = 1;
    if(PlatformOpen(&Platform, "Rotation lab", 800, 600) && InitializeRenderer(&Renderer))
    {
        ExitCode = 0;
        InitializeText(&Text);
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

            UpdateLab(&Lab, &Shown, &Input, PlatformFrameTime(&Platform));

            Camera.Aspect = (f64)View.Width / (f64)View.Height;
            DrawLab(&Renderer, &Geometry, &Lab, &Shown, Camera, View);
            HandlePanelKeys(&Text, &HideMath, &Input);
            if(!HideMath)
            {
                DrawLabMath(&Text, &Lab, View);
            }

            char Title[160];
            snprintf(Title, sizeof(Title),
                     "Rotation lab | %s | error %.2e | spin %s | arrow %s | H math | -/= text size | Esc quits",
                     (Lab.Mode == Rotation_Matrix) ? "Matrix" : "Quaternion",
                     RotationError(&Lab),
                     Lab.Spinning ? "on" : "off",
                     Shown.ArrowHidden ? "off" : "on");
            PlatformSetTitle(&Platform, Title);

            SDL_GL_SwapWindow(Platform.Window);
        }
    }

    PlatformClose(&Platform);
    return ExitCode;
}
