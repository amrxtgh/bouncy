#pragma once
#include "core/lab/command.h"
#include "core/lab/orientation.h"
#include "core/math/mat4.h"
#include "core/math/math_utils.h"

// The rotation lab's state: the cube's orientation, spin, and arrow visibility.
// Commands and time come in; nothing here touches the window or the GPU.
class RotationLab {
public:
    void apply(Command command) {
        switch (command) {
            case Command::RotateX:
                orientation_.rotate(Vec3{1.0, 0.0, 0.0}, key_step);
                break;
            case Command::RotateY:
                orientation_.rotate(Vec3{0.0, 1.0, 0.0}, key_step);
                break;
            case Command::RotateZ:
                orientation_.rotate(Vec3{0.0, 0.0, 1.0}, key_step);
                break;
            case Command::Reset:
                orientation_.reset();
                break;
            case Command::UseMatrix:
                orientation_.set_mode(RotationMode::Matrix);
                break;
            case Command::UseQuaternion:
                orientation_.set_mode(RotationMode::Quaternion);
                break;
            case Command::ToggleSpin:
                spinning_ = !spinning_;
                break;
            case Command::ToggleArrow:
                arrow_visible_ = !arrow_visible_;
                break;
            case Command::Quit:
                break;
        }
    }

    void update(Real dt) {
        if (spinning_) {
            orientation_.rotate(Vec3{0.0, 1.0, 0.0}, spin_rate * dt);
        }
    }

    const Orientation& orientation() const {
        return orientation_;
    }

    Mat4 model() const {
        return Mat4::from_mat3(orientation_.matrix());
    }

    bool spinning() const {
        return spinning_;
    }

    bool arrow_visible() const {
        return arrow_visible_;
    }

private:
    static constexpr Real key_step = radians(10.0);
    static constexpr Real spin_rate = radians(45.0);

    Orientation orientation_;
    bool spinning_ = false;
    bool arrow_visible_ = true;
};
