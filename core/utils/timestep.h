#pragma once
#include "core/utils/types.h"

// How many fixed steps of length dt the passed time is worth. The remainder is kept
// in the accumulator for next time.
inline u32
StepsDue(f64 *Accumulator, f64 FrameTime, f64 dt)
{
    u32 Result = 0;
    *Accumulator += FrameTime;
    while(*Accumulator >= dt)
    {
        *Accumulator -= dt;
        ++Result;
    }
    return Result;
}
