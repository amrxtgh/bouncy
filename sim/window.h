#pragma once

#include <SDL3/SDL.h>

class Window {
public:
    Window(const char* title, int width, int height);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // Handles pending events. Returns false once the window should close.
    bool poll_events();
    void swap_buffers();

private:
    void destroy();

    SDL_Window* window_ = nullptr;
    SDL_GLContext context_ = nullptr;
    bool closing_ = false;
};
