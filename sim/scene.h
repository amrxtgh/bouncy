#pragma once

#include "core/geometry/lines.h"
#include "core/lab/camera.h"
#include "core/lab/rotation_lab.h"
#include "sim/renderer.h"

#include <vector>

// Builds the lab's geometry once and draws it each frame.
class Scene {
public:
    Scene();

    void draw(const RotationLab& lab, const Camera& camera) const;

private:
    Renderer renderer_;
    std::vector<Segment> grid_;
    Segment axis_x_;
    Segment axis_y_;
    Segment axis_z_;
    std::vector<Segment> cube_;
    std::vector<Segment> arrow_;
};
