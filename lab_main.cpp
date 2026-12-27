#include "core/lab/camera.h"
#include "core/lab/command.h"
#include "core/lab/rotation_lab.h"
#include "core/math/math_utils.h"
#include "sim/scene.h"
#include "sim/window.h"

#include <exception>
#include <format>
#include <iostream>
#include <vector>

namespace {

const char* mode_name(RotationMode mode) {
    return mode == RotationMode::Matrix ? "Matrix" : "Quaternion";
}

}

int main() {
    try {
        // The window is declared first so the GL context outlives the scene's GL objects.
        Window window("Rotation lab", 800, 600);
        Scene scene;
        RotationLab lab;

        const Camera camera{
            Vec3{4.0, 3.0, 6.0},
            Vec3{0.0, 0.0, 0.0},
            Vec3{0.0, 1.0, 0.0},
            radians(45.0),
            800.0 / 600.0,
            0.1,
            100.0
        };

        std::vector<Command> commands;
        bool running = true;

        while (running) {
            commands.clear();
            running = window.poll_events(commands);

            for (Command command : commands) {
                if (command == Command::Quit) {
                    running = false;
                }
                lab.apply(command);
            }

            lab.update(window.frame_time());
            scene.draw(lab, camera);

            window.set_title(std::format(
                "Rotation lab | {} | error {:.2e} | spin {} | arrow {} | Esc quits",
                mode_name(lab.orientation().mode()),
                lab.orientation().error(),
                lab.spinning() ? "on" : "off",
                lab.arrow_visible() ? "on" : "off"
            ));

            window.swap_buffers();
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }

    return 0;
}
