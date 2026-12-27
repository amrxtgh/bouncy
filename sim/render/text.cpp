// The HUD: text on a dark panel, using the 8x8 debug font built into SDL.
// Glyphs are only scaled by whole numbers, so they stay sharp.
#pragma once
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "sim/render/gl.h"
#include "sim/render/viewport.h"

// The atlas is one row of 8x8 cells, one per printable ASCII character.
#define FIRST_GLYPH 32
#define GLYPH_COUNT 95
#define GLYPH_SIZE 8
#define LINE_GAP 1
#define MAX_TEXT_SCALE 6
// The widest panel line, in characters.
#define PANEL_COLUMNS 40
#define MAX_QUADS 2048
#define FLOATS_PER_QUAD (6 * 8)
#define PANEL_MARGIN 12
#define PANEL_PADDING 12

global_variable const color HudText = {0.66f, 0.93f, 1.00f};
global_variable const color HudHeading = {0.99f, 0.91f, 0.04f};
global_variable const color HudPanel = {0.02f, 0.04f, 0.07f};
global_variable const color HudEdge = {0.00f, 0.90f, 1.00f};

struct text_renderer
{
    b32 Ready;
    // Added to the automatic scale by the - and = keys.
    s32 ScaleStep;
    GLuint Program;
    GLuint VertexArray;
    GLuint VertexBuffer;
    GLuint Texture;
    GLint ScreenLocation;

    // Screen pixels per font pixel.
    int Scale;

    // Two triangles per quad, x y u v r g b a per vertex. A negative u means solid colour.
    // The first two quads are the panel, so they draw behind the text.
    f32 Vertices[FLOATS_PER_QUAD * MAX_QUADS];
    u32 QuadCount;

    // The cursor and sizes, in pixels from the top left.
    int Y;
    int WidestLine;
    int Width;
    int Height;
};

// Draws every glyph into a surface with SDL's software renderer, then uploads it.
internal b32
BuildGlyphTexture(text_renderer *Text)
{
    b32 Result = false;

    SDL_Surface *Surface = SDL_CreateSurface(GLYPH_COUNT * GLYPH_SIZE, GLYPH_SIZE, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *Software = Surface ? SDL_CreateSoftwareRenderer(Surface) : 0;
    if(Software)
    {
        SDL_SetRenderDrawColor(Software, 0, 0, 0, 0);
        SDL_RenderClear(Software);
        SDL_SetRenderDrawColor(Software, 255, 255, 255, 255);
        for(u32 Index = 0; Index < GLYPH_COUNT; ++Index)
        {
            char Glyph[2] = {(char)(FIRST_GLYPH + Index), 0};
            SDL_RenderDebugText(Software, (f32)(Index * GLYPH_SIZE), 0.0f, Glyph);
        }
        SDL_RenderPresent(Software);

        glGenTextures(1, &Text->Texture);
        glBindTexture(GL_TEXTURE_2D, Text->Texture);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, Surface->pitch / 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, Surface->w, Surface->h, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, Surface->pixels);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        Result = true;
    }

    SDL_DestroyRenderer(Software);
    SDL_DestroySurface(Surface);
    return Result;
}

// On failure the program still runs, without the HUD.
internal void
InitializeText(text_renderer *Text)
{
    const char *VertexSource =
        "#version 330 core\n"
        "layout (location = 0) in vec4 aVertex;\n"
        "layout (location = 1) in vec4 aColor;\n"
        "uniform vec2 uScreen;\n"
        "out vec2 vUv;\n"
        "out vec4 vColor;\n"
        "void main() {\n"
        "    vec2 P = 2.0 * aVertex.xy / uScreen - 1.0;\n"
        "    gl_Position = vec4(P.x, -P.y, 0.0, 1.0);\n"
        "    vUv = aVertex.zw;\n"
        "    vColor = aColor;\n"
        "}\n";

    const char *FragmentSource =
        "#version 330 core\n"
        "uniform sampler2D uFont;\n"
        "in vec2 vUv;\n"
        "in vec4 vColor;\n"
        "out vec4 FragColor;\n"
        "void main() {\n"
        "    float Coverage = (vUv.x < 0.0) ? 1.0 : texture(uFont, vUv).a;\n"
        "    FragColor = vec4(vColor.rgb, vColor.a * Coverage);\n"
        "}\n";

    GLuint VertexShader = CompileShader(GL_VERTEX_SHADER, VertexSource);
    GLuint FragmentShader = CompileShader(GL_FRAGMENT_SHADER, FragmentSource);

    Text->Program = glCreateProgram();
    glAttachShader(Text->Program, VertexShader);
    glAttachShader(Text->Program, FragmentShader);
    glLinkProgram(Text->Program);
    glDeleteShader(VertexShader);
    glDeleteShader(FragmentShader);

    GLint Linked = 0;
    glGetProgramiv(Text->Program, GL_LINK_STATUS, &Linked);
    if(!Linked)
    {
        SDL_Log("No HUD, the text shader did not link");
        return;
    }
    Text->ScreenLocation = glGetUniformLocation(Text->Program, "uScreen");

    glGenVertexArrays(1, &Text->VertexArray);
    glGenBuffers(1, &Text->VertexBuffer);
    glBindVertexArray(Text->VertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, Text->VertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Text->Vertices), 0, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(f32), 0);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(f32), (void *)(4 * sizeof(f32)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);

    Text->Ready = BuildGlyphTexture(Text);
    if(!Text->Ready)
    {
        SDL_Log("No HUD, could not build the glyphs: %s", SDL_GetError());
    }
}

internal void
SetQuad(text_renderer *Text, u32 Index, int X, int Y, int Width, int Height,
        f32 U0, f32 V0, f32 U1, f32 V1, color Color, f32 Alpha)
{
    f32 X0 = (f32)X, Y0 = (f32)Y, X1 = (f32)(X + Width), Y1 = (f32)(Y + Height);
    f32 R = Color.R, G = Color.G, B = Color.B;
    f32 Quad[FLOATS_PER_QUAD] =
    {
        X0, Y0, U0, V0, R, G, B, Alpha,
        X1, Y0, U1, V0, R, G, B, Alpha,
        X1, Y1, U1, V1, R, G, B, Alpha,
        X0, Y0, U0, V0, R, G, B, Alpha,
        X1, Y1, U1, V1, R, G, B, Alpha,
        X0, Y1, U0, V1, R, G, B, Alpha,
    };
    memcpy(Text->Vertices + FLOATS_PER_QUAD * Index, Quad, sizeof(Quad));
}

// Starts a panel at the top left. The scale follows the window: the largest one at
// which Lines of text fit its height and the panel stays within half of its width.
internal void
BeginText(text_renderer *Text, viewport Window, u32 Lines)
{
    Text->Width = Window.Width;
    Text->Height = Window.Height;

    s32 FitHeight = (Window.Height - 2 * (PANEL_MARGIN + PANEL_PADDING)) / (s32)(Lines * (GLYPH_SIZE + LINE_GAP));
    s32 FitWidth = (Window.Width / 2) / (PANEL_COLUMNS * GLYPH_SIZE);
    s32 Automatic = (s32)Clamp(1, (FitHeight < FitWidth) ? FitHeight : FitWidth, MAX_TEXT_SCALE);

    Text->Scale = (int)Clamp(1, Automatic + Text->ScaleStep, MAX_TEXT_SCALE);
    // Forget presses past the limits, so the opposite key responds at once.
    Text->ScaleStep = Text->Scale - Automatic;
    Text->Y = PANEL_MARGIN + PANEL_PADDING;
    Text->WidestLine = 0;
    Text->QuadCount = 2;
}

internal void
PushLine(text_renderer *Text, color Color, const char *Format, va_list Arguments)
{
    char Line[128];
    SDL_vsnprintf(Line, sizeof(Line), Format, Arguments);

    int Cell = GLYPH_SIZE * Text->Scale;
    int X = PANEL_MARGIN + PANEL_PADDING;
    int Length = 0;
    for(; Line[Length]; ++Length, X += Cell)
    {
        s32 Glyph = Line[Length] - FIRST_GLYPH;
        if((Glyph > 0) && (Glyph < GLYPH_COUNT) && (Text->QuadCount < MAX_QUADS))
        {
            SetQuad(Text, Text->QuadCount++, X, Text->Y, Cell, Cell,
                    (f32)Glyph / GLYPH_COUNT, 0, (f32)(Glyph + 1) / GLYPH_COUNT, 1, Color, 1.0f);
        }
    }
    if(Length * Cell > Text->WidestLine)
    {
        Text->WidestLine = Length * Cell;
    }
    Text->Y += Cell + LINE_GAP * Text->Scale;
}

internal void
TextLine(text_renderer *Text, const char *Format, ...)
{
    va_list Arguments;
    va_start(Arguments, Format);
    PushLine(Text, HudText, Format, Arguments);
    va_end(Arguments);
}

internal void
TextHeading(text_renderer *Text, const char *Format, ...)
{
    va_list Arguments;
    va_start(Arguments, Format);
    PushLine(Text, HudHeading, Format, Arguments);
    va_end(Arguments);
}

internal void
EndText(text_renderer *Text)
{
    if(Text->Ready)
    {
        int Width = Text->WidestLine + 2 * PANEL_PADDING;
        int Height = Text->Y + PANEL_PADDING - PANEL_MARGIN;
        SetQuad(Text, 0, PANEL_MARGIN, PANEL_MARGIN, Width, Height, -1, 0, -1, 0, HudPanel, 0.85f);
        SetQuad(Text, 1, PANEL_MARGIN, PANEL_MARGIN, 3, Height, -1, 0, -1, 0, HudEdge, 1.0f);

        glViewport(0, 0, Text->Width, Text->Height);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(Text->Program);
        glUniform2f(Text->ScreenLocation, (f32)Text->Width, (f32)Text->Height);
        glBindTexture(GL_TEXTURE_2D, Text->Texture);
        glBindVertexArray(Text->VertexArray);
        glBindBuffer(GL_ARRAY_BUFFER, Text->VertexBuffer);
        glBufferSubData(GL_ARRAY_BUFFER, 0, FLOATS_PER_QUAD * sizeof(f32) * Text->QuadCount, Text->Vertices);
        glDrawArrays(GL_TRIANGLES, 0, 6 * Text->QuadCount);
        glDisable(GL_BLEND);
    }
}
