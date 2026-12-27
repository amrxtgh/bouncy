#pragma once
#include "core/math/math_utils.h"

#include <assert.h>
#include <stdint.h>

typedef uint32_t u32;
typedef int32_t s32;
typedef int32_t b32;

#define internal static
#define global_variable static
#define local_persist static

#define ArrayCount(Array) (sizeof(Array) / sizeof((Array)[0]))
#define Assert(Expression) assert(Expression)

inline Real
Minimum(Real A, Real B)
{
    return (A < B) ? A : B;
}

inline Real
Maximum(Real A, Real B)
{
    return (A > B) ? A : B;
}

inline Real
Clamp(Real Min, Real Value, Real Max)
{
    return Minimum(Maximum(Value, Min), Max);
}
