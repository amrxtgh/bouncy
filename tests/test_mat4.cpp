#include "core/math/mat4.h"
#include "core/math/math_utils.h"

#include <array>
#include <cassert>
#include <cmath>
#include <iostream>

static std::array<Real, 4> transform4(const Mat4& M, const std::array<Real, 4>& in) {
    std::array<Real, 4> out{};
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            out[row] += M.at(row, col) * in[col];
        }
    }
    return out;
}

// Applies M to a point (w = 1), then divides by w the way the GPU does.
static Vec3 project(const Mat4& M, Vec3 p) {
    const std::array<Real, 4> c = transform4(M, {p.x, p.y, p.z, 1.0});
    return Vec3{c[0] / c[3], c[1] / c[3], c[2] / c[3]};
}

static bool same_vec(Vec3 a, Vec3 b) {
    return nearly_equal(a.x, b.x) && nearly_equal(a.y, b.y) && nearly_equal(a.z, b.z);
}

int main() {
    // Identity leaves a point unchanged
    const Mat4 I = Mat4::identity();
    assert(same_vec(project(I, Vec3{1.0, 2.0, 3.0}), Vec3{1.0, 2.0, 3.0}));

    // Multiplying by the identity changes nothing
    const Mat4 V = Mat4::look_at(Vec3{3.0, 4.0, 5.0}, Vec3{0.0, 0.0, 0.0}, Vec3{0.0, 1.0, 0.0});
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            assert(nearly_equal((I * V).at(row, col), V.at(row, col)));
            assert(nearly_equal((V * I).at(row, col), V.at(row, col)));
        }
    }

    // (P * V) applied to a point equals P applied after V
    const Mat4 P = Mat4::perspective(radians(60.0), 16.0 / 9.0, 0.1, 100.0);
    const std::array<Real, 4> h{1.0, 2.0, -7.0, 1.0};
    const std::array<Real, 4> combined = transform4(P * V, h);
    const std::array<Real, 4> stepwise = transform4(P, transform4(V, h));
    for (int i = 0; i < 4; ++i) {
        assert(nearly_equal(combined[i], stepwise[i]));
    }

    // look_at: the eye moves to the origin, and the target lands on -z at its distance
    const Vec3 eye{3.0, 4.0, 5.0};
    const Vec3 target{0.0, 0.0, 0.0};
    assert(same_vec(project(V, eye), Vec3{0.0, 0.0, 0.0}));
    assert(same_vec(project(V, target), Vec3{0.0, 0.0, -std::sqrt(50.0)}));

    // look_at from +z toward the origin: world +x is view +x, and up stays up
    const Mat4 simple = Mat4::look_at(Vec3{0.0, 0.0, 5.0}, Vec3{0.0, 0.0, 0.0}, Vec3{0.0, 1.0, 0.0});
    assert(same_vec(project(simple, Vec3{1.0, 0.0, 0.0}), Vec3{1.0, 0.0, -5.0}));
    assert(same_vec(project(simple, Vec3{0.0, 1.0, 0.0}), Vec3{0.0, 1.0, -5.0}));

    // perspective: the near plane maps to -1 and the far plane to +1 on z
    const Real near_plane = 0.5;
    const Real far_plane = 50.0;
    const Mat4 P90 = Mat4::perspective(radians(90.0), 1.0, near_plane, far_plane);
    assert(nearly_equal(project(P90, Vec3{0.0, 0.0, -near_plane}).z, -1.0));
    assert(nearly_equal(project(P90, Vec3{0.0, 0.0, -far_plane}).z, 1.0));

    // perspective: 90 degrees, square aspect: a point at (1, 1, -1) reaches the screen corner
    const Vec3 corner = project(P90, Vec3{1.0, 1.0, -1.0});
    assert(nearly_equal(corner.x, 1.0));
    assert(nearly_equal(corner.y, 1.0));

    // perspective: aspect 2 halves x, so (2, 1, -1) still reaches the right edge
    const Mat4 P_wide = Mat4::perspective(radians(90.0), 2.0, near_plane, far_plane);
    const Vec3 edge = project(P_wide, Vec3{2.0, 1.0, -1.0});
    assert(nearly_equal(edge.x, 1.0));
    assert(nearly_equal(edge.y, 1.0));

    // to_gl: 16 floats in column-major order (index = col * 4 + row)
    const std::array<float, 16> gl = V.to_gl();
    for (int i = 0; i < 16; ++i) {
        assert(nearly_equal(gl[i], V.m[i]));
    }
    assert(nearly_equal(gl[1], V.at(1, 0)));
    assert(nearly_equal(gl[4], V.at(0, 1)));

    // from_mat3: the rotation fills the top-left block, and the rest stays identity
    const Mat3 rx = Mat3::rotation_x(0.4);
    const Mat4 from_rx = Mat4::from_mat3(rx);
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            assert(nearly_equal(from_rx.at(row, col), rx.at(row, col)));
        }
    }
    assert(nearly_equal(from_rx.at(3, 3), 1.0));
    assert(nearly_equal(from_rx.at(0, 3), 0.0));
    assert(nearly_equal(from_rx.at(3, 0), 0.0));
    assert(same_vec(project(from_rx, Vec3{0.0, 1.0, 0.0}), Vec3{0.0, std::cos(0.4), std::sin(0.4)}));

    std::cout << "Mat4 tests passed!\n";
    return 0;
}
