#pragma once
#include <stdio.h>
#include "core/utils/types.h"
#include "core/utils/arena.h"

struct file_contents
{
    u8 *Bytes; // 0 if the file could not be read
    size_t Size;
};

// Reads a whole file into the arena, with a zero byte after the end.
inline file_contents
ReadFile(const char *Path, arena *Arena)
{
    file_contents Result = {};

    FILE *File = fopen(Path, "rb");
    if(File)
    {
        fseek(File, 0, SEEK_END);
        long Size = ftell(File);
        fseek(File, 0, SEEK_SET);

        if((Size >= 0) && ArenaHasRoom(Arena, (size_t)Size + 1))
        {
            u8 *Bytes = PushArray(Arena, (size_t)Size + 1, u8);
            if(fread(Bytes, 1, (size_t)Size, File) == (size_t)Size)
            {
                Result.Bytes = Bytes;
                Result.Size = (size_t)Size;
            }
        }
        fclose(File);
    }

    return Result;
}
