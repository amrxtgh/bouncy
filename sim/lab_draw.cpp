// Draws the rotation lab. Included by lab_main.cpp.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/lab.h"
#include "sim/renderer.cpp"

global_variable const color ColorGreen = {0.30f, 1.00f, 0.30f};
global_variable const color ColorBlue = {0.30f, 0.50f, 1.00f};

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
DrawLab(renderer *Renderer, lab_geometry *Geometry, lab_state *Lab, camera Camera, viewport View)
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
    if(!Lab->ArrowHidden)
    {
        DrawSegments(Renderer, Geometry->Arrow.Segments, Geometry->Arrow.Count, ColorYellow);
    }
}
