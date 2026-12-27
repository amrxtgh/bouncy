#pragma once

// Library headers come before the macros below, so the macros cannot rewrite them.
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t u8;
typedef uint32_t u32;
typedef int32_t s32;
typedef int32_t b32;
typedef float f32;
typedef double f64;

#define internal static
#define global_variable static
#define local_persist static

#define ArrayCount(Array) (sizeof(Array) / sizeof((Array)[0]))
#define Assert(Expression) assert(Expression)

#define EPSILON 1e-5
#define PI 3.14159265358979323846

inline f64 Minimum(f64 A, f64 B) {return (A < B) ? A : B;}
inline f64 Maximum(f64 A, f64 B) {return (A > B) ? A : B;}
inline f64 Clamp(f64 Min, f64 Value, f64 Max) {return Minimum(Maximum(Value, Min), Max);}
inline f64 Radians(f64 Degrees) {return Degrees * PI / 180.0;}
inline b32 NearlyEqual(f64 A, f64 B) {return fabs(A - B) <= EPSILON;}

//
// Arena: one block of memory, pushed in order and cleared all at once.
//

struct arena
{
    u8 *Base;
    size_t Size;
    size_t Used;
};

inline arena
MakeArena(void *Memory, size_t Size)
{
    arena Result = {(u8 *)Memory, Size, 0};
    return Result;
}

// Returns zeroed memory, 16-byte aligned relative to the base.
inline void *
ArenaPush(arena *Arena, size_t Size)
{
    size_t Start = (Arena->Used + 15) & ~(size_t)15;
    Assert((Start <= Arena->Size) && (Size <= Arena->Size - Start));
    Arena->Used = Start + Size;
    return memset(Arena->Base + Start, 0, Size);
}

inline void
ArenaClear(arena *Arena)
{
    Arena->Used = 0;
}

#define PushArray(Arena, Count, type) ((type *)ArenaPush((Arena), (Count) * sizeof(type)))

//
// Input, filled by the platform layer once per frame.
//

enum key
{
    // Key_1 to Key_4 stay in order.
    Key_1, Key_2, Key_3, Key_4,
    Key_Up, Key_Down,
    Key_X, Key_Y, Key_Z,
    Key_R, Key_M, Key_Q, Key_V,
    Key_Space,
    Key_Escape,

    Key_Count,
};

struct button_state
{
    b32 EndedDown;
    u32 HalfTransitionCount;
};

struct app_input
{
    // From -1 to 1 across the view, with y pointing up.
    f64 MouseX;
    f64 MouseY;

    b32 QuitRequested;
    button_state Keys[Key_Count];
};

inline b32
WasPressed(button_state Button)
{
    b32 Result = ((Button.HalfTransitionCount > 1) ||
                  ((Button.HalfTransitionCount == 1) && Button.EndedDown));
    return Result;
}
