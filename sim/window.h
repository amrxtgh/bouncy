#pragma once

#include "core/lab/command.h"
#include "core/math/math_utils.h"

#include <SDL3/SDL.h>

#include <string>
#include <vector>

class Window {
public:
    Window(const char* title, int width, int height);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // Appends key presses to commands. Returns false once the window should close.
    bool poll_events(std::vector<Command>& commands);
    void swap_buffers();

    // Seconds since the previous call.
    Real frame_time();
    void set_title(const std::string& title);

private:
    void destroy();

    SDL_Window* window_ = nullptr;
    SDL_GLContext context_ = nullptr;
    Uint64 last_counter_ = 0;
    bool closing_ = false;
};
