#pragma once
#include "core/scenes/sandbox.h"

// What is shown and remembered for drawing. The simulation does not depend on it.

#define TRAIL_LENGTH 240

struct sandbox_view
{
    u32 Selected;
    b32 ShowArrows;

    // Recent positions in comparison mode, one ring buffer per integrator.
    v3 Trails[Integrator_Count][TRAIL_LENGTH];
    u32 TrailCount;
    u32 TrailNext;
};

inline void
ClearTrails(sandbox_view *View)
{
    View->TrailCount = 0;
    View->TrailNext = 0;
}

inline void
RecordTrails(sandbox_view *View, sandbox_state *State)
{
    for(u32 Index = 0; Index < Integrator_Count; ++Index)
    {
        View->Trails[Index][View->TrailNext] = State->Bodies[Index].P;
    }
    View->TrailNext = (View->TrailNext + 1) % TRAIL_LENGTH;
    if(View->TrailCount < TRAIL_LENGTH)
    {
        ++View->TrailCount;
    }
}
