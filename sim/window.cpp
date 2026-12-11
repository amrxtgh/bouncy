#include "sim/window.h"

#include <glad/gl.h>

#include <stdexcept>
#include <string>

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

bool Window::poll_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            closing_ = true;
        }
    }
    return !closing_;
}

void Window::swap_buffers() {
    SDL_GL_SwapWindow(window_);
}
