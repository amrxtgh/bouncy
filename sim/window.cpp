#include "sim/window.h"

#include "sim/input.h"

#include <glad/gl.h>

#include <stdexcept>

namespace {

GLADapiproc load_gl(const char* name) {
    return reinterpret_cast<GLADapiproc>(SDL_GL_GetProcAddress(name));
}

[[noreturn]] void fail(const char* what) {
    throw std::runtime_error(std::string(what) + ": " + SDL_GetError());
}

}

Window::Window(const char* title, int width, int height) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fail("SDL_Init failed");
    }

    try {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

        window_ = SDL_CreateWindow(title, width, height, SDL_WINDOW_OPENGL);
        if (!window_) {
            fail("SDL_CreateWindow failed");
        }

        context_ = SDL_GL_CreateContext(window_);
        if (!context_) {
            fail("SDL_GL_CreateContext failed");
        }

        if (!gladLoadGL(load_gl)) {
            throw std::runtime_error("gladLoadGL failed");
        }

        SDL_GL_SetSwapInterval(1);
        glViewport(0, 0, width, height);
        last_counter_ = SDL_GetPerformanceCounter();
    } catch (...) {
        destroy();
        throw;
    }
}

Window::~Window() {
    destroy();
}

void Window::destroy() {
    if (context_) {
        SDL_GL_DestroyContext(context_);
        context_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    SDL_Quit();
}

bool Window::poll_events(std::vector<Command>& commands) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            closing_ = true;
        } else if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
            if (const auto command = command_for_key(event.key.key)) {
                commands.push_back(*command);
            }
        }
    }
    return !closing_;
}

void Window::swap_buffers() {
    SDL_GL_SwapWindow(window_);
}

Real Window::frame_time() {
    const Uint64 now = SDL_GetPerformanceCounter();
    const Real seconds = static_cast<Real>(now - last_counter_)
                       / static_cast<Real>(SDL_GetPerformanceFrequency());
    last_counter_ = now;
    return seconds;
}

void Window::set_title(const std::string& title) {
    SDL_SetWindowTitle(window_, title.c_str());
}
