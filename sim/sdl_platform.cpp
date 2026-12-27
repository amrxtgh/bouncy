// Window, GL context, input and timing. Included by main.cpp (unity build).
#include "core/game.h"

#include <glad/gl.h>
#include <SDL3/SDL.h>

struct platform
{
    SDL_Window *Window;
    SDL_GLContext Context;
    Uint64 LastCounter;
};

internal GLADapiproc
PlatformLoadGL(const char *Name)
{
    return (GLADapiproc)SDL_GL_GetProcAddress(Name);
}

internal b32
PlatformOpen(platform *Platform, const char *Title, int Width, int Height)
{
    b32 Result = false;

    if(SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

        Platform->Window = SDL_CreateWindow(Title, Width, Height, SDL_WINDOW_OPENGL);
        if(Platform->Window)
        {
            Platform->Context = SDL_GL_CreateContext(Platform->Window);
        }

        if(Platform->Context && gladLoadGL(PlatformLoadGL))
        {
            SDL_GL_SetSwapInterval(1);
            glViewport(0, 0, Width, Height);
            Platform->LastCounter = SDL_GetPerformanceCounter();
            Result = true;
        }
    }

    if(!Result)
    {
        SDL_Log("Could not open the window: %s", SDL_GetError());
    }

    return Result;
}

internal void
PlatformClose(platform *Platform)
{
    if(Platform->Context)
    {
        SDL_GL_DestroyContext(Platform->Context);
    }
    if(Platform->Window)
    {
        SDL_DestroyWindow(Platform->Window);
    }
    SDL_Quit();
}

internal void
ProcessKey(button_state *Button, b32 IsDown)
{
    if(Button->EndedDown != IsDown)
    {
        Button->EndedDown = IsDown;
        ++Button->HalfTransitionCount;
    }
}

internal void
PlatformProcessInput(platform *Platform, game_input *Input)
{
    for(u32 Index = 0; Index < ArrayCount(Input->Buttons); ++Index)
    {
        Input->Buttons[Index].HalfTransitionCount = 0;
    }

    SDL_Event Event;
    while(SDL_PollEvent(&Event))
    {
        switch(Event.type)
        {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            {
                ProcessKey(&Input->Quit, true);
            } break;

            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
            {
                b32 IsDown = Event.key.down;
                switch(Event.key.key)
                {
                    case SDLK_1: {ProcessKey(&Input->Milestones[Milestone_Spring], IsDown);} break;
                    case SDLK_2: {ProcessKey(&Input->Milestones[Milestone_Ponytail], IsDown);} break;
                    case SDLK_3: {ProcessKey(&Input->Milestones[Milestone_Collision], IsDown);} break;
                    case SDLK_4: {ProcessKey(&Input->Milestones[Milestone_Chain3D], IsDown);} break;
                    case SDLK_UP: {ProcessKey(&Input->MoreDamping, IsDown);} break;
                    case SDLK_DOWN: {ProcessKey(&Input->LessDamping, IsDown);} break;
                    case SDLK_R: {ProcessKey(&Input->Reset, IsDown);} break;
                    case SDLK_ESCAPE: {ProcessKey(&Input->Quit, IsDown);} break;
                }
            } break;
        }
    }

    float MouseX = 0.0f;
    float MouseY = 0.0f;
    SDL_GetMouseState(&MouseX, &MouseY);

    int Width = 1;
    int Height = 1;
    SDL_GetWindowSize(Platform->Window, &Width, &Height);

    Input->MouseX = 2.0 * MouseX / Width - 1.0;
    Input->MouseY = 1.0 - 2.0 * MouseY / Height;
}

// Seconds since the previous call.
internal Real
PlatformFrameTime(platform *Platform)
{
    Uint64 Counter = SDL_GetPerformanceCounter();
    Real Result = ((Real)(Counter - Platform->LastCounter) /
                   (Real)SDL_GetPerformanceFrequency());
    Platform->LastCounter = Counter;
    return Result;
}
