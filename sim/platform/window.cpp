// Window, GL context, input and timing.
#pragma once
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/utils/types.h"
#include "sim/platform/input.h"
#include "sim/render/viewport.h"

// After a stall, drop time instead of running a long burst of steps.
#define MAX_FRAME_TIME 0.25

struct platform
{
    SDL_Window *Window;
    SDL_GLContext Context;
    Uint64 LastCounter;
    char Title[160];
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
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);

        SDL_WindowFlags Flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
        Platform->Window = SDL_CreateWindow(Title, Width, Height, Flags);
        if(!Platform->Window)
        {
            // Antialiasing is optional, so try again without it.
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);
            Platform->Window = SDL_CreateWindow(Title, Width, Height, Flags);
        }
        if(Platform->Window)
        {
            Platform->Context = SDL_GL_CreateContext(Platform->Window);
        }

        if(Platform->Context && gladLoadGL(PlatformLoadGL))
        {
            SDL_GL_SetSwapInterval(1);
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

// The largest rectangle of the given aspect ratio. An aspect of 0 fills the window.
internal viewport
PlatformViewport(platform *Platform, f64 Aspect)
{
    int Width = 1;
    int Height = 1;
    SDL_GetWindowSizeInPixels(Platform->Window, &Width, &Height);
    Width = (Width > 0) ? Width : 1;
    Height = (Height > 0) ? Height : 1;

    viewport Result = {0, 0, Width, Height};
    if(Aspect > 0.0)
    {
        if(Width > Height * Aspect)
        {
            Result.Width = (int)(Height * Aspect);
        }
        else
        {
            Result.Height = (int)(Width / Aspect);
        }
        Result.X = (Width - Result.Width) / 2;
        Result.Y = (Height - Result.Height) / 2;
    }
    return Result;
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
PlatformProcessInput(platform *Platform, app_input *Input, viewport View)
{
    local_persist const SDL_Keycode Codes[Key_Count] =
    {
        SDLK_1, SDLK_2, SDLK_3, SDLK_4,
        SDLK_UP, SDLK_DOWN,
        SDLK_X, SDLK_Y, SDLK_Z,
        SDLK_R, SDLK_M, SDLK_Q, SDLK_V, SDLK_H,
        SDLK_MINUS, SDLK_EQUALS,
        SDLK_SPACE,
        SDLK_LEFT, SDLK_RIGHT,
        SDLK_N, SDLK_F, SDLK_B, SDLK_TAB,
        SDLK_LEFTBRACKET, SDLK_RIGHTBRACKET,
        SDLK_G, SDLK_W, SDLK_D, SDLK_A,
        SDLK_K, SDLK_I, SDLK_C, SDLK_P,
        SDLK_COMMA, SDLK_PERIOD,
        SDLK_ESCAPE,
    };

    for(u32 Index = 0; Index < Key_Count; ++Index)
    {
        Input->Keys[Index].HalfTransitionCount = 0;
    }
    Input->MouseLeft.HalfTransitionCount = 0;

    SDL_Event Event;
    while(SDL_PollEvent(&Event))
    {
        switch(Event.type)
        {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            {
                Input->QuitRequested = true;
            } break;

            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
            {
                for(u32 Index = 0; Index < Key_Count; ++Index)
                {
                    if(Event.key.key == Codes[Index])
                    {
                        ProcessKey(&Input->Keys[Index], Event.key.down);
                    }
                }
            } break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
            {
                if(Event.button.button == SDL_BUTTON_LEFT)
                {
                    ProcessKey(&Input->MouseLeft, Event.button.down);
                }
            } break;
        }
    }

    f32 MouseX = 0.0f;
    f32 MouseY = 0.0f;
    SDL_GetMouseState(&MouseX, &MouseY);

    // The mouse is in window units; the viewport is in pixels.
    f64 Density = SDL_GetWindowPixelDensity(Platform->Window);
    Input->MouseX = Clamp(-1.0, 2.0 * (Density * MouseX - View.X) / View.Width - 1.0, 1.0);
    Input->MouseY = Clamp(-1.0, 1.0 - 2.0 * (Density * MouseY - View.Y) / View.Height, 1.0);
}

internal void
PlatformSetTitle(platform *Platform, const char *Title)
{
    if(SDL_strncmp(Platform->Title, Title, sizeof(Platform->Title) - 1) != 0)
    {
        SDL_strlcpy(Platform->Title, Title, sizeof(Platform->Title));
        SDL_SetWindowTitle(Platform->Window, Title);
    }
}

// Seconds since the previous call, capped at MAX_FRAME_TIME.
internal f64
PlatformFrameTime(platform *Platform)
{
    Uint64 Counter = SDL_GetPerformanceCounter();
    f64 Result = ((f64)(Counter - Platform->LastCounter) /
                  (f64)SDL_GetPerformanceFrequency());
    Platform->LastCounter = Counter;
    return Minimum(Result, MAX_FRAME_TIME);
}
