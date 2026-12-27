// Draws the game state as points and lines. Included by main.cpp (unity build).
#include "core/game.h"
#include "core/math/mat4.h"

#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <math.h>

#define MAX_DEBUG_VERTICES 512

struct debug_draw
{
    GLuint Program;
    GLuint VertexArray;
    GLuint VertexBuffer;
    GLint MvpLocation;
    GLint ColorLocation;

    // The primitive being built.
    float Vertices[3 * MAX_DEBUG_VERTICES];
    u32 VertexCount;
};

struct color
{
    float R, G, B;
};

global_variable const color ColorGrey = {0.35f, 0.35f, 0.40f};
global_variable const color ColorRed = {1.00f, 0.30f, 0.30f};
global_variable const color ColorWhite = {0.95f, 0.95f, 0.95f};
global_variable const color ColorYellow = {1.00f, 0.85f, 0.20f};

internal GLuint
CompileShader(GLenum Type, const char *Source)
{
    GLuint Shader = glCreateShader(Type);
    glShaderSource(Shader, 1, &Source, 0);
    glCompileShader(Shader);
    return Shader;
}

internal b32
InitializeDebugDraw(debug_draw *Draw)
{
    const char *VertexSource =
        "#version 330 core\n"
        "layout (location = 0) in vec3 aPos;\n"
        "uniform mat4 uMvp;\n"
        "void main() { gl_Position = uMvp * vec4(aPos, 1.0); }\n";

    const char *FragmentSource =
        "#version 330 core\n"
        "uniform vec3 uColor;\n"
        "out vec4 FragColor;\n"
        "void main() { FragColor = vec4(uColor, 1.0); }\n";

    GLuint VertexShader = CompileShader(GL_VERTEX_SHADER, VertexSource);
    GLuint FragmentShader = CompileShader(GL_FRAGMENT_SHADER, FragmentSource);

    Draw->Program = glCreateProgram();
    glAttachShader(Draw->Program, VertexShader);
    glAttachShader(Draw->Program, FragmentShader);
    glLinkProgram(Draw->Program);
    glDeleteShader(VertexShader);
    glDeleteShader(FragmentShader);

    // A shader that failed to compile also fails the link.
    GLint Linked = 0;
    glGetProgramiv(Draw->Program, GL_LINK_STATUS, &Linked);
    if(!Linked)
    {
        char Log[1024];
        glGetProgramInfoLog(Draw->Program, sizeof(Log), 0, Log);
        SDL_Log("Shader link failed: %s", Log);
    }

    Draw->MvpLocation = glGetUniformLocation(Draw->Program, "uMvp");
    Draw->ColorLocation = glGetUniformLocation(Draw->Program, "uColor");

    glGenVertexArrays(1, &Draw->VertexArray);
    glGenBuffers(1, &Draw->VertexBuffer);
    glBindVertexArray(Draw->VertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, Draw->VertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Draw->Vertices), 0, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), 0);
    glEnableVertexAttribArray(0);

    return Linked;
}

internal void
PushVertex(debug_draw *Draw, Vec3 P)
{
    Assert(Draw->VertexCount < MAX_DEBUG_VERTICES);
    float *Dest = Draw->Vertices + 3 * Draw->VertexCount++;
    Dest[0] = (float)P.x;
    Dest[1] = (float)P.y;
    Dest[2] = (float)P.z;
}

// Draws the pushed vertices and empties the list.
internal void
Flush(debug_draw *Draw, GLenum Primitive, color Color)
{
    glUniform3f(Draw->ColorLocation, Color.R, Color.G, Color.B);
    glBufferSubData(GL_ARRAY_BUFFER, 0, 3 * sizeof(float) * Draw->VertexCount, Draw->Vertices);
    glDrawArrays(Primitive, 0, Draw->VertexCount);
    Draw->VertexCount = 0;
}

internal void
DrawPoint(debug_draw *Draw, Vec3 P, float Size, color Color)
{
    glPointSize(Size);
    PushVertex(Draw, P);
    Flush(Draw, GL_POINTS, Color);
}

// Three circles around the centre, one in each coordinate plane.
internal void
DrawSphere(debug_draw *Draw, sphere Sphere, color Color)
{
    u32 Sides = 48;
    for(u32 Plane = 0; Plane < 3; ++Plane)
    {
        for(u32 Side = 0; Side < Sides; ++Side)
        {
            Real Angle = 2.0 * PI * Side / Sides;
            Real U = Sphere.Radius * cos(Angle);
            Real V = Sphere.Radius * sin(Angle);

            Vec3 Offset = {U, V, 0.0};
            if(Plane == 1) {Offset = {U, 0.0, V};}
            if(Plane == 2) {Offset = {0.0, U, V};}

            PushVertex(Draw, Sphere.Center + Offset);
        }
        Flush(Draw, GL_LINE_LOOP, Color);
    }
}

internal void
DrawGrid(debug_draw *Draw, s32 HalfCells, Real Y, color Color)
{
    for(s32 Index = -HalfCells; Index <= HalfCells; ++Index)
    {
        PushVertex(Draw, Vec3{(Real)-HalfCells, Y, (Real)Index});
        PushVertex(Draw, Vec3{(Real)HalfCells, Y, (Real)Index});
        PushVertex(Draw, Vec3{(Real)Index, Y, (Real)-HalfCells});
        PushVertex(Draw, Vec3{(Real)Index, Y, (Real)HalfCells});
    }
    Flush(Draw, GL_LINES, Color);
}

internal void
DrawGame(debug_draw *Draw, game_state *State)
{
    glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Flat view for the first three milestones, perspective for the 3D one.
    Mat4 Mvp = Mat4::identity();
    Mvp.at(0, 0) = 1.0 / HALF_WIDTH;
    Mvp.at(1, 1) = 1.0 / HALF_HEIGHT;
    if(State->Milestone == Milestone_Chain3D)
    {
        Mvp = (Mat4::perspective(radians(45.0), HALF_WIDTH / HALF_HEIGHT, 0.1, 100.0) *
               Mat4::look_at(Vec3{4.0, 2.0, 6.0}, Vec3{0.0, -0.5, 0.0}, Vec3{0.0, 1.0, 0.0}));
    }

    glUseProgram(Draw->Program);
    glUniformMatrix4fv(Draw->MvpLocation, 1, GL_FALSE, Mvp.to_gl().data());
    glBindVertexArray(Draw->VertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, Draw->VertexBuffer);

    if(State->Milestone == Milestone_Chain3D)
    {
        DrawGrid(Draw, 5, -2.5, ColorGrey);
    }

    Vec3 AnchorP = GetAnchorP(State);
    if(State->Milestone == Milestone_Spring)
    {
        Vec3 P = {0.0, State->Spring.P, 0.0};
        PushVertex(Draw, AnchorP);
        PushVertex(Draw, P);
        Flush(Draw, GL_LINES, ColorGrey);
        DrawPoint(Draw, AnchorP, 8.0f, ColorRed);
        DrawPoint(Draw, P, 16.0f, ColorYellow);
    }
    else
    {
        chain *Chain = &State->Chain;
        if(Chain->HasCollider)
        {
            DrawSphere(Draw, Chain->Collider, ColorGrey);
        }

        for(u32 Index = 0; Index < Chain->Count; ++Index)
        {
            PushVertex(Draw, Chain->Particles[Index].P);
        }
        Flush(Draw, GL_LINE_STRIP, ColorWhite);

        glPointSize(6.0f);
        for(u32 Index = 0; Index < Chain->Count; ++Index)
        {
            PushVertex(Draw, Chain->Particles[Index].P);
        }
        Flush(Draw, GL_POINTS, ColorYellow);

        DrawPoint(Draw, Chain->Particles[0].P, 10.0f, ColorRed);
    }
}
