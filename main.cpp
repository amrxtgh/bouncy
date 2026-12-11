#include "sim/renderer.h"
#include "sim/window.h"

#include <exception>
#include <iostream>

int main() {
    try {
        // The window is declared first so the GL context outlives the renderer's GL objects.
        Window window("Bouncy", 800, 600);
        Renderer renderer;

        while (window.poll_events()) {
            renderer.clear();
            renderer.draw_triangle();
            window.swap_buffers();
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }

    return 0;
}
