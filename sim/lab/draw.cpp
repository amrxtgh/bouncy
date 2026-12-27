// Draws the rotation lab.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/scenes/lab.h"
#include "sim/lab/controls.cpp"
#include "sim/render/camera.h"
#include "sim/render/lines.cpp"

// Built once, in an arena that lives as long as the program.
struct lab_geometry
{
    segment_array Grid;
    segment AxisX;
    segment AxisY;
    segment AxisZ;
    segment_array Cube;
    segment_array Arrow;
};

internal lab_geometry
MakeLabGeometry(arena *Arena)
{
    lab_geometry Result = {};
    Result.Grid = GroundGrid(Arena, 5, 1.0, -1.5);
    Result.AxisX = AxisLine({1.0, 0.0, 0.0}, 2.5);
    Result.AxisY = AxisLine({0.0, 1.0, 0.0}, 2.5);
    Result.AxisZ = AxisLine({0.0, 0.0, 1.0}, 2.5);
    Result.Cube = CubeEdges(Arena, 0.5);
    Result.Arrow = Arrow(Arena, {0.0, 0.0, 0.0}, {1.2, 0.6, 0.5}, 0.3, 0.12);
    return Result;
}

internal void
DrawLab(renderer *Renderer, lab_geometry *Geometry, lab_state *Lab, lab_view *Shown, camera Camera, viewport View)
{
    BeginFrame(Renderer, View, true);

    mat4 ViewProjection = ProjectionMatrix(Camera) * ViewMatrix(Camera);
    SetTransform(Renderer, ViewProjection);
    DrawSegments(Renderer, Geometry->Grid.Segments, Geometry->Grid.Count, ColorGrey);
    DrawSegments(Renderer, &Geometry->AxisX, 1, ColorRed);
    DrawSegments(Renderer, &Geometry->AxisY, 1, ColorGreen);
    DrawSegments(Renderer, &Geometry->AxisZ, 1, ColorBlue);

    SetTransform(Renderer, ViewProjection * ToMat4(GetRotation(Lab)));
    DrawSegments(Renderer, Geometry->Cube.Segments, Geometry->Cube.Count, ColorWhite);
    if(!Shown->ArrowHidden)
    {
        DrawSegments(Renderer, Geometry->Arrow.Segments, Geometry->Arrow.Count, ColorYellow);
    }
}
