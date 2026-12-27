#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"
#include "core/utils/arena.h"

// Line lists to draw.

struct segment
{
    v3 A;
    v3 B;
};

struct segment_array
{
    segment *Segments;
    u32 Count;
};

inline segment_array
PushSegments(arena *Arena, u32 Count)
{
    segment_array Result = {PushArray(Arena, Count, segment), Count};
    return Result;
}

// The 12 edges of an axis-aligned cube centred on the origin.
inline segment_array
CubeEdges(arena *Arena, f64 HalfSize)
{
    v3 Corners[8];
    for(u32 Index = 0; Index < 8; ++Index)
    {
        Corners[Index] = {(Index & 1) ? HalfSize : -HalfSize,
                          (Index & 2) ? HalfSize : -HalfSize,
                          (Index & 4) ? HalfSize : -HalfSize};
    }

    segment_array Result = PushSegments(Arena, 12);
    u32 At = 0;
    for(u32 I = 0; I < 8; ++I)
    {
        for(u32 J = I + 1; J < 8; ++J)
        {
            u32 Differ = I ^ J;
            if((Differ == 1) || (Differ == 2) || (Differ == 4))
            {
                Result.Segments[At++] = {Corners[I], Corners[J]};
            }
        }
    }
    return Result;
}

// Lines along X and Z on the plane Y, from -HalfCells to +HalfCells.
inline segment_array
GroundGrid(arena *Arena, s32 HalfCells, f64 Spacing, f64 Y)
{
    f64 Extent = HalfCells * Spacing;

    segment_array Result = PushSegments(Arena, 2 * (2*HalfCells + 1));
    u32 At = 0;
    for(s32 Index = -HalfCells; Index <= HalfCells; ++Index)
    {
        f64 Offset = Index * Spacing;
        Result.Segments[At++] = {{-Extent, Y, Offset}, {Extent, Y, Offset}};
        Result.Segments[At++] = {{Offset, Y, -Extent}, {Offset, Y, Extent}};
    }
    return Result;
}

// A line from the origin along Direction.
inline segment
AxisLine(v3 Direction, f64 Size)
{
    segment Result = {{0.0, 0.0, 0.0}, Direction * Size};
    return Result;
}

// The shaft from Tail to Tip, then four lines that form the head.
inline segment_array
Arrow(arena *Arena, v3 Tail, v3 Tip, f64 HeadLength, f64 HeadWidth)
{
    v3 Direction = Normalize(Tip - Tail);
    v3 Base = Tip - Direction * HeadLength;

    v3 Side = Cross(Direction, v3{0.0, 0.0, 1.0});
    if(Length(Side) < EPSILON)
    {
        Side = Cross(Direction, v3{1.0, 0.0, 0.0});
    }
    Side = Normalize(Side);
    v3 Up = Cross(Direction, Side);

    segment_array Result = PushSegments(Arena, 5);
    Result.Segments[0] = {Tail, Tip};
    Result.Segments[1] = {Tip, Base + Side * HeadWidth};
    Result.Segments[2] = {Tip, Base - Side * HeadWidth};
    Result.Segments[3] = {Tip, Base + Up * HeadWidth};
    Result.Segments[4] = {Tip, Base - Up * HeadWidth};
    return Result;
}
