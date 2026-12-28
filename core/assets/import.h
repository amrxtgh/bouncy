#pragma once
#include "core/utils/types.h"
#include "core/assets/model.h"
#include "core/utils/arena.h"

// Loads a model file. Returns false and explains why in Error if the file cannot be used.
// The code is in import.cpp, which is compiled on its own.
b32 ImportModel(model *Model, const char *Path, arena *Arena, char *Error, size_t ErrorSize);
