#pragma once
#include "core/utils/types.h"

// Xorshift. The same seed gives the same numbers on every run. The seed must not be 0.
inline f64
RandomBetween(u32 *State, f64 Min, f64 Max)
{
    u32 X = *State;
    X ^= X << 13;
    X ^= X >> 17;
    X ^= X << 5;
    *State = X;
    return Min + (Max - Min) * ((f64)X / 4294967295.0);
}
