#include "core/geometry/lines.h"
#include "core/lab/camera.h"
#include "core/math/math_utils.h"
#include "core/math/mat4.h"

#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

static bool same_vec(Vec3 a, Vec3 b) {
    return nearly_equal(a.x, b.x) && nearly_equal(a.y, b.y) && nearly_equal(a.z, b.z);
}

static Vec3 transform_point(const Mat4& M, Vec3 p) {
    return Vec3{
        M.at(0, 0) * p.x + M.at(0, 1) * p.y + M.at(0, 2) * p.z + M.at(0, 3),
        M.at(1, 0) * p.x + M.at(1, 1) * p.y + M.at(1, 2) * p.z + M.at(1, 3),
        M.at(2, 0) * p.x + M.at(2, 1) * p.y + M.at(2, 2) * p.z + M.at(2, 3)
    };
}

int main() {
    // Cube: 12 edges, each changing exactly one coordinate, with every corner at +-half
    const Real half = 0.5;
    const std::vector<Segment> edges = cube_edges(half);
    assert(edges.size() == 12);
    for (const Segment& edge : edges) {
        int changed = 0;
        changed += nearly_equal(edge.a.x, edge.b.x) ? 0 : 1;
        changed += nearly_equal(edge.a.y, edge.b.y) ? 0 : 1;
        changed += nearly_equal(edge.a.z, edge.b.z) ? 0 : 1;
        assert(changed == 1);

        for (Vec3 corner : {edge.a, edge.b}) {
            assert(nearly_equal(std::abs(corner.x), half));
            assert(nearly_equal(std::abs(corner.y), half));
            assert(nearly_equal(std::abs(corner.z), half));
        }
    }

    // Ground grid: 2 * (2n + 1) lines, all on the plane y = -1.5
    const std::vector<Segment> grid = ground_grid(5, 1.0, -1.5);
    assert(grid.size() == 22);
    for (const Segment& line : grid) {
        assert(nearly_equal(line.a.y, -1.5));
        assert(nearly_equal(line.b.y, -1.5));
    }

    // Axis: from the origin to direction * length
    const Segment up_axis = axis(Vec3{0.0, 1.0, 0.0}, 2.0);
    assert(same_vec(up_axis.a, Vec3{0.0, 0.0, 0.0}));
    assert(same_vec(up_axis.b, Vec3{0.0, 2.0, 0.0}));

    // Arrow: the shaft, then four head lines that start at the tip, end head_length back
    // along the shaft, and sit head_width away from it
    const Vec3 tail{0.0, 0.0, 0.0};
    const Vec3 tip{1.2, 0.6, 0.5};
    const Real head_length = 0.3;
    const Real head_width = 0.12;
    const std::vector<Segment> parts = arrow(tail, tip, head_length, head_width);
    assert(parts.size() == 5);
    assert(same_vec(parts[0].a, tail));
    assert(same_vec(parts[0].b, tip));

    const Vec3 direction = (tip - tail).normalized();
    const Vec3 base = tip - direction * head_length;
    for (std::size_t i = 1; i < parts.size(); ++i) {
        assert(same_vec(parts[i].a, tip));
        assert(nearly_equal((tip - parts[i].b).dot(direction), head_length));
        assert(nearly_equal((parts[i].b - base).length(), head_width));
    }

    // Camera: the eye maps to the origin, and the projection is the perspective matrix
    const Camera camera{
        Vec3{4.0, 3.0, 6.0}, Vec3{0.0, 0.0, 0.0}, Vec3{0.0, 1.0, 0.0},
        radians(45.0), 800.0 / 600.0, 0.1, 100.0
    };
    assert(same_vec(transform_point(camera.view(), camera.eye), Vec3{0.0, 0.0, 0.0}));

    const Mat4 expected = Mat4::perspective(radians(45.0), 800.0 / 600.0, 0.1, 100.0);
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            assert(nearly_equal(camera.projection().at(row, col), expected.at(row, col)));
        }
    }

    std::cout << "Geometry tests passed!\n";
    return 0;
}
