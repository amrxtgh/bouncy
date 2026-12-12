#include "sim/input.h"

std::optional<Command> command_for_key(SDL_Keycode key) {
    switch (key) {
        case SDLK_X:
            return Command::RotateX;
        case SDLK_Y:
            return Command::RotateY;
        case SDLK_Z:
            return Command::RotateZ;
        case SDLK_R:
            return Command::Reset;
        case SDLK_M:
            return Command::UseMatrix;
        case SDLK_Q:
            return Command::UseQuaternion;
        case SDLK_SPACE:
            return Command::ToggleSpin;
        case SDLK_V:
            return Command::ToggleArrow;
        case SDLK_ESCAPE:
            return Command::Quit;
        default:
            return std::nullopt;
    }
}
