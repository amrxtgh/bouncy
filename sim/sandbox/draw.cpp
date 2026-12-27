// Draws the particle sandbox.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/scenes/sandbox.h"
#include "sim/render/camera.h"
#include "sim/render/lines.cpp"
#include "sim/sandbox/view.h"

#define CAMERA_FOV Radians(45.0)
// Arrow length per unit of speed and of acceleration.
#define VELOCITY_SCALE 0.2
#define ACCELERATION_SCALE 0.08

global_variable const color ColorCyan = {0.20f, 0.80f, 1.00f};
global_variable const color ColorViolet = {0.75f, 0.45f, 1.00f};
global_variable const color ColorOrange = {1.00f, 0.55f, 0.15f};

// In comparison mode, one color for each integrator.
global_variable const color MethodColors[Integrator_Count] =
{
    {1.00f, 0.55f, 0.15f}, // explicit Euler: orange
    {1.00f, 0.85f, 0.20f}, // semi-implicit: yellow
    {0.20f, 0.80f, 1.00f}, // Verlet: cyan
    {0.75f, 0.45f, 1.00f}, // RK4: violet
};

internal void
DrawArrow(renderer *Renderer, arena *Arena, v3 Tail, v3 Vector, color Color)
{
    f64 Size = Length(Vector);
    if(Size > 0.05)
    {
        f64 Head = Minimum(0.15, 0.4 * Size);
        segment_array Lines = Arrow(Arena, Tail, Tail + Vector, Head, 0.4 * Head);
        DrawSegments(Renderer, Lines.Segments, Lines.Count, Color);
    }
}

internal void
DrawSandbox(renderer *Renderer, sandbox_state *State, sandbox_view *Shown, orbit *Orbit, viewport View, arena *Arena)
{
    BeginFrame(Renderer, View, true);

    v3 Offset = {cos(Orbit->Pitch) * sin(Orbit->Yaw),
                 sin(Orbit->Pitch),
                 cos(Orbit->Pitch) * cos(Orbit->Yaw)};
    // The field of view is fixed vertically, so step back when the window is narrow.
    f64 Aspect = (f64)View.Width / (f64)View.Height;
    v3 Eye = Orbit->Target + Offset * (Orbit->Distance / Minimum(1.0, Aspect));
    mat4 Mvp = (Perspective(CAMERA_FOV, Aspect, 0.1, 100.0) *
                LookAt(Eye, Orbit->Target, {0.0, 1.0, 0.0}));
    SetTransform(Renderer, Mvp);

    segment_array Grid = GroundGrid(Arena, 3, 1.0, State->Box.Min.y);
    DrawSegments(Renderer, Grid.Segments, Grid.Count, ColorGrey);

    if(!State->Compare)
    {
        // Stretch a unit cube to the shape of the box.
        v3 Center = (State->Box.Min + State->Box.Max) * 0.5;
        v3 Half = (State->Box.Max - State->Box.Min) * 0.5;
        segment_array Edges = CubeEdges(Arena, 1.0);
        for(u32 Index = 0; Index < Edges.Count; ++Index)
        {
            v3 *Ends[2] = {&Edges.Segments[Index].A, &Edges.Segments[Index].B};
            for(u32 End = 0; End < 2; ++End)
            {
                *Ends[End] = {Center.x + Half.x * Ends[End]->x,
                              Center.y + Half.y * Ends[End]->y,
                              Center.z + Half.z * Ends[End]->z};
            }
        }
        DrawSegments(Renderer, Edges.Segments, Edges.Count, ColorGrey);
    }

    if(State->Forces.AttractorOn)
    {
        DrawPoint(Renderer, State->Forces.Attractor, 8.0f, ColorRed);
    }

    if(State->Compare)
    {
        for(u32 Method = 0; Method < Integrator_Count; ++Method)
        {
            u32 First = (Shown->TrailNext + TRAIL_LENGTH - Shown->TrailCount) % TRAIL_LENGTH;
            for(u32 Index = 0; Index < Shown->TrailCount; ++Index)
            {
                PushVertex(Renderer, Shown->Trails[Method][(First + Index) % TRAIL_LENGTH]);
            }
            Flush(Renderer, GL_LINE_STRIP, MethodColors[Method]);
        }
    }

    // Pixels covered by one unit of length at a distance of one unit.
    f64 PixelsPerUnit = 0.5 * View.Height / tan(0.5 * CAMERA_FOV);
    v3 Forward = Offset * -1.0;

    for(u32 Index = 0; Index < State->Count; ++Index)
    {
        body *Body = State->Bodies + Index;
        f64 Depth = Maximum(0.1, Inner(Body->P - Eye, Forward));
        f32 Size = (f32)(2.0 * Body->Radius * PixelsPerUnit / Depth);
        color Color = ColorYellow;
        if(State->Compare)
        {
            // Bodies that agree sit on top of each other, so each one is smaller.
            Size *= 1.0f - 0.22f * Index;
            Color = MethodColors[Index];
        }

        if(Index == Shown->Selected)
        {
            // Drawn first and larger, so it shows as an outline.
            DrawPoint(Renderer, Body->P, Size + 6.0f, ColorWhite);
        }
        DrawPoint(Renderer, Body->P, Size, Color);

        if(Shown->ShowArrows)
        {
            DrawArrow(Renderer, Arena, Body->P, Body->dP * VELOCITY_SCALE, ColorGreen);
            DrawArrow(Renderer, Arena, Body->P, Body->ddP * ACCELERATION_SCALE, ColorRed);
        }
    }
}
