// Draws the game state. Included by main.cpp.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/game.h"
#include "sim/renderer.cpp"

// Three circles around the centre, one in each coordinate plane.
internal void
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

internal void
DrawGame(renderer *Renderer, game_state *State, viewport View, arena *FrameArena)
{
    // Flat view for the first three milestones, perspective for the 3D one.
    b32 Is3D = (State->Milestone == Milestone_Chain3D);
    BeginFrame(Renderer, View, Is3D);

    mat4 Mvp = Identity4();
    Mvp.E[0][0] = 1.0 / HALF_WIDTH;
    Mvp.E[1][1] = 1.0 / HALF_HEIGHT;
    if(Is3D)
    {
        Mvp = (Perspective(Radians(45.0), HALF_WIDTH / HALF_HEIGHT, 0.1, 100.0) *
               LookAt({4.0, 2.0, 6.0}, {0.0, -0.5, 0.0}, {0.0, 1.0, 0.0}));
    }
    SetTransform(Renderer, Mvp);

    if(Is3D)
    {
        segment_array Grid = GroundGrid(FrameArena, 5, 1.0, -2.5);
        DrawSegments(Renderer, Grid.Segments, Grid.Count, ColorGrey);
    }

    v3 AnchorP = GetAnchorP(State);
    if(State->Milestone == Milestone_Spring)
    {
        v3 P = {0.0, State->Spring.P, 0.0};
        segment Link = {AnchorP, P};
        DrawSegments(Renderer, &Link, 1, ColorGrey);
        DrawPoint(Renderer, AnchorP, 8.0f, ColorRed);
        DrawPoint(Renderer, P, 16.0f, ColorYellow);
    }
    else
    {
        chain *Chain = &State->Chain;
        if(Chain->HasCollider)
        {
            DrawSphere(Renderer, Chain->Collider, ColorGrey);
        }

        for(u32 Index = 0; Index < Chain->Count; ++Index)
        {
            PushVertex(Renderer, Chain->Particles[Index].P);
        }
        Flush(Renderer, GL_LINE_STRIP, ColorWhite);

        glPointSize(6.0f);
        for(u32 Index = 0; Index < Chain->Count; ++Index)
        {
            PushVertex(Renderer, Chain->Particles[Index].P);
        }
        Flush(Renderer, GL_POINTS, ColorYellow);

        DrawPoint(Renderer, Chain->Particles[0].P, 10.0f, ColorRed);
    }
}
