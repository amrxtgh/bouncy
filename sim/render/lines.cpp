// Draws points and lines.
#pragma once
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/collision/sphere.h"
#include "core/math/math.h"
#include "sim/render/gl.h"
#include "sim/render/shapes.h"
#include "sim/render/viewport.h"

#define MAX_VERTICES 512

struct renderer
{
    GLuint Program;
    GLuint VertexArray;
    GLuint VertexBuffer;
    GLint MvpLocation;
    GLint ColorLocation;

    // The primitive being built.
    f32 Vertices[3 * MAX_VERTICES];
    u32 VertexCount;
};

internal b32
InitializeRenderer(renderer *Renderer)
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

    Renderer->Program = glCreateProgram();
    glAttachShader(Renderer->Program, VertexShader);
    glAttachShader(Renderer->Program, FragmentShader);
    glLinkProgram(Renderer->Program);
    glDeleteShader(VertexShader);
    glDeleteShader(FragmentShader);

    // A shader that failed to compile also fails the link.
    GLint Linked = 0;
    glGetProgramiv(Renderer->Program, GL_LINK_STATUS, &Linked);
    if(!Linked)
    {
        char Log[1024];
        glGetProgramInfoLog(Renderer->Program, sizeof(Log), 0, Log);
        SDL_Log("Shader link failed: %s", Log);
    }

    Renderer->MvpLocation = glGetUniformLocation(Renderer->Program, "uMvp");
    Renderer->ColorLocation = glGetUniformLocation(Renderer->Program, "uColor");

    glGenVertexArrays(1, &Renderer->VertexArray);
    glGenBuffers(1, &Renderer->VertexBuffer);
    glBindVertexArray(Renderer->VertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, Renderer->VertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Renderer->Vertices), 0, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(f32), 0);
    glEnableVertexAttribArray(0);

    // LEQUAL lets later primitives draw over earlier ones at the same depth.
    glDepthFunc(GL_LEQUAL);

    return Linked;
}

// Makes this the active renderer again after another one has drawn.
internal void
UseRenderer(renderer *Renderer)
{
    glUseProgram(Renderer->Program);
    glBindVertexArray(Renderer->VertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, Renderer->VertexBuffer);
}

internal void
BeginFrame(renderer *Renderer, viewport View, b32 DepthTest)
{
    glViewport(View.X, View.Y, View.Width, View.Height);
    glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if(DepthTest)
    {
        glEnable(GL_DEPTH_TEST);
    }
    else
    {
        glDisable(GL_DEPTH_TEST);
    }

    UseRenderer(Renderer);
}

internal void
SetTransform(renderer *Renderer, mat4 Mvp)
{
    f32 Elements[16];
    ToColumnMajor(Mvp, Elements);
    glUniformMatrix4fv(Renderer->MvpLocation, 1, GL_FALSE, Elements);
}

internal void
PushVertex(renderer *Renderer, v3 P)
{
    Assert(Renderer->VertexCount < MAX_VERTICES);
    f32 *Dest = Renderer->Vertices + 3 * Renderer->VertexCount++;
    Dest[0] = (f32)P.x;
    Dest[1] = (f32)P.y;
    Dest[2] = (f32)P.z;
}

// Draws the pushed vertices and empties the list.
internal void
Flush(renderer *Renderer, GLenum Primitive, color Color)
{
    glUniform3f(Renderer->ColorLocation, Color.R, Color.G, Color.B);
    glBufferSubData(GL_ARRAY_BUFFER, 0, 3 * sizeof(f32) * Renderer->VertexCount, Renderer->Vertices);
    glDrawArrays(Primitive, 0, Renderer->VertexCount);
    Renderer->VertexCount = 0;
}

internal void
DrawSegments(renderer *Renderer, segment *Segments, u32 Count, color Color)
{
    for(u32 Index = 0; Index < Count; ++Index)
    {
        PushVertex(Renderer, Segments[Index].A);
        PushVertex(Renderer, Segments[Index].B);
    }
    Flush(Renderer, GL_LINES, Color);
}

internal inline void
DrawPoint(renderer *Renderer, v3 P, f32 Size, color Color)
{
    glPointSize(Size);
    PushVertex(Renderer, P);
    Flush(Renderer, GL_POINTS, Color);
}

// Three circles around the centre, one in each coordinate plane.
internal inline void
DrawSphere(renderer *Renderer, sphere Sphere, color Color)
{
    u32 Sides = 48;
    for(u32 Plane = 0; Plane < 3; ++Plane)
    {
        for(u32 Side = 0; Side < Sides; ++Side)
        {
            f64 Angle = 2.0 * PI * Side / Sides;
            f64 U = Sphere.Radius * cos(Angle);
            f64 V = Sphere.Radius * sin(Angle);

            v3 Offset = {U, V, 0.0};
            if(Plane == 1) {Offset = {U, 0.0, V};}
            if(Plane == 2) {Offset = {0.0, U, V};}

            PushVertex(Renderer, Sphere.Center + Offset);
        }
        Flush(Renderer, GL_LINE_LOOP, Color);
    }
}
