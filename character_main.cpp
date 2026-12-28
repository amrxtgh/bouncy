// The character viewer. Unity build, like main.cpp.
// Library headers come first, so the macros in core/utils/types.h cannot rewrite them.
#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <stdio.h>

#include "core/assets/import.h"
#include "core/scenes/character.h"
#include "core/utils/arena.h"
#include "sim/character/controls.cpp"
#include "sim/character/draw.cpp"
#include "sim/character/panel.cpp"
#include "sim/common/hud_controls.cpp"
#include "sim/platform/window.cpp"

// Only the part a model really uses takes up memory.
#define MODEL_MEMORY (512ull * 1024 * 1024)

int
main(int ArgumentCount, char **Arguments)
{
    local_persist model Model;
    local_persist character_state State;
    local_persist character_view Shown;
    local_persist app_input Input;
    local_persist renderer Renderer;
    local_persist skinned_renderer Skinned;
    local_persist text_renderer Text;
    b32 HideMath = false;
    local_persist u8 ModelMemory[MODEL_MEMORY];
    arena ModelArena = MakeArena(ModelMemory, sizeof(ModelMemory));
    local_persist u8 FrameMemory[256 * 1024];
    arena FrameArena = MakeArena(FrameMemory, sizeof(FrameMemory));
    platform Platform = {};

    const char *Path = (ArgumentCount > 1) ? Arguments[1] : "models/long-hair.vrm";
    const char *Slash = strrchr(Path, '/');
    const char *Name = Slash ? Slash + 1 : Path;

    char Error[256];
    if(!ImportModel(&Model, Path, &ModelArena, Error, sizeof(Error)))
    {
        fprintf(stderr, "Could not load %s: %s\n", Path, Error);
        return 1;
    }

    int ExitCode = 1;
    if(PlatformOpen(&Platform, "Character", 1024, 720) &&
       InitializeRenderer(&Renderer) && InitializeSkinned(&Skinned))
    {
        ExitCode = 0;
        InitializeText(&Text);
        UploadModel(&Skinned, &Model, &ModelArena);
        InitializeCharacter(&State, &Model);

        char Title[160];
        snprintf(Title, sizeof(Title), "Character | %s", Name);
        PlatformSetTitle(&Platform, Title);

        orbit Orbit = OrbitAround(&State);
        f64 Accumulator = 0.0;
        // Loading took a while; do not simulate it.
        PlatformFrameTime(&Platform);
        for(;;)
        {
            ArenaClear(&FrameArena);

            viewport View = PlatformViewport(&Platform, 0.0);
            PlatformProcessInput(&Platform, &Input, View);
            if(Input.QuitRequested || WasPressed(Input.Keys[Key_Escape]))
            {
                break;
            }
            HandleCharacterInput(&State, &Shown, &Input);
            HandlePanelKeys(&Text, &HideMath, &Input);

            f64 FrameTime = PlatformFrameTime(&Platform);
            UpdateCharacterCamera(&Orbit, &Input, ModelHeight(&Model), FrameTime);
            DragCharacter(&State, &Shown, &Orbit, View, &Input);
            RunCharacter(&State, &Input, &Accumulator, FrameTime);

            DrawCharacter(&Renderer, &Skinned, &State, &Shown, &Orbit, View, &FrameArena);
            if(!HideMath)
            {
                DrawCharacterMath(&Text, &State, &Shown, Name, View);
            }

            SDL_GL_SwapWindow(Platform.Window);
        }
    }

    PlatformClose(&Platform);
    return ExitCode;
}
