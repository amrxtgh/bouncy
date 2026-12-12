#pragma once

#include "core/lab/command.h"

#include <SDL3/SDL.h>

#include <optional>

std::optional<Command> command_for_key(SDL_Keycode key);
