#pragma once
#include "core/utils/types.h"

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
