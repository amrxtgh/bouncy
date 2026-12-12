#include "sim/scene.h"

namespace {

constexpr Color kGrey{0.35f, 0.35f, 0.40f};
constexpr Color kRed{1.00f, 0.30f, 0.30f};
constexpr Color kGreen{0.30f, 1.00f, 0.30f};
constexpr Color kBlue{0.30f, 0.50f, 1.00f};
constexpr Color kWhite{0.95f, 0.95f, 0.95f};
constexpr Color kYellow{1.00f, 0.85f, 0.20f};

}

Scene::Scene()
    : grid_(ground_grid(5, 1.0, -1.5)),
      axis_x_(axis(Vec3{1.0, 0.0, 0.0}, 2.5)),
      axis_y_(axis(Vec3{0.0, 1.0, 0.0}, 2.5)),
      axis_z_(axis(Vec3{0.0, 0.0, 1.0}, 2.5)),
      cube_(cube_edges(0.5)),
      arrow_(arrow(Vec3{0.0, 0.0, 0.0}, Vec3{1.2, 0.6, 0.5}, 0.3, 0.12)) {}

void Scene::draw(const RotationLab& lab, const Camera& camera) const {
    const Mat4 view_projection = camera.projection() * camera.view();
    const Mat4 body_transform = view_projection * lab.model();

    renderer_.clear();
    renderer_.draw(grid_, kGrey, view_projection);
    renderer_.draw({axis_x_}, kRed, view_projection);
    renderer_.draw({axis_y_}, kGreen, view_projection);
    renderer_.draw({axis_z_}, kBlue, view_projection);
    renderer_.draw(cube_, kWhite, body_transform);

    if (lab.arrow_visible()) {
        renderer_.draw(arrow_, kYellow, body_transform);
    }
}
