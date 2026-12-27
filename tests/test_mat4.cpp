#include <array>
#include <cassert>
#include <cmath>
#include <iostream>

#include "core/math/math.h"

static std::array<f64, 4> transform4(const mat4& M, const std::array<f64, 4>& in) {
    std::array<f64, 4> out{};
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            out[row] += M.E[row][col] * in[col];
        }
    }
    return out;
}

// Applies M to a point (w = 1), then divides by w the way the GPU does.
static v3 project(const mat4& M, v3 p) {
    const std::array<f64, 4> c = transform4(M, {p.x, p.y, p.z, 1.0});
    return v3{c[0] / c[3], c[1] / c[3], c[2] / c[3]};
}

static bool same_vec(v3 a, v3 b) {
    return NearlyEqual(a.x, b.x) && NearlyEqual(a.y, b.y) && NearlyEqual(a.z, b.z);
}

int main() {
    // Identity leaves a point unchanged
    const mat4 I = Identity4();
    assert(same_vec(project(I, v3{1.0, 2.0, 3.0}), v3{1.0, 2.0, 3.0}));

    // Multiplying by the identity changes nothing
    const mat4 V = LookAt(v3{3.0, 4.0, 5.0}, v3{0.0, 0.0, 0.0}, v3{0.0, 1.0, 0.0});
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            assert(NearlyEqual((I * V).E[row][col], V.E[row][col]));
            assert(NearlyEqual((V * I).E[row][col], V.E[row][col]));
        }
    }

    // (P * V) applied to a point equals P applied after V
    const mat4 P = Perspective(Radians(60.0), 16.0 / 9.0, 0.1, 100.0);
    const std::array<f64, 4> h{1.0, 2.0, -7.0, 1.0};
    const std::array<f64, 4> combined = transform4(P * V, h);
    const std::array<f64, 4> stepwise = transform4(P, transform4(V, h));
    for (int i = 0; i < 4; ++i) {
        assert(NearlyEqual(combined[i], stepwise[i]));
    }

    // look_at: the eye moves to the origin, and the target lands on -z at its distance
    const v3 eye{3.0, 4.0, 5.0};
    const v3 target{0.0, 0.0, 0.0};
    assert(same_vec(project(V, eye), v3{0.0, 0.0, 0.0}));
    assert(same_vec(project(V, target), v3{0.0, 0.0, -std::sqrt(50.0)}));

    // look_at from +z toward the origin: world +x is view +x, and up stays up
    const mat4 simple = LookAt(v3{0.0, 0.0, 5.0}, v3{0.0, 0.0, 0.0}, v3{0.0, 1.0, 0.0});
    assert(same_vec(project(simple, v3{1.0, 0.0, 0.0}), v3{1.0, 0.0, -5.0}));
    assert(same_vec(project(simple, v3{0.0, 1.0, 0.0}), v3{0.0, 1.0, -5.0}));

    // perspective: the near plane maps to -1 and the far plane to +1 on z
    const f64 near_plane = 0.5;
    const f64 far_plane = 50.0;
    const mat4 P90 = Perspective(Radians(90.0), 1.0, near_plane, far_plane);
    assert(NearlyEqual(project(P90, v3{0.0, 0.0, -near_plane}).z, -1.0));
    assert(NearlyEqual(project(P90, v3{0.0, 0.0, -far_plane}).z, 1.0));

    // perspective: 90 degrees, square aspect: a point at (1, 1, -1) reaches the screen corner
    const v3 corner = project(P90, v3{1.0, 1.0, -1.0});
    assert(NearlyEqual(corner.x, 1.0));
    assert(NearlyEqual(corner.y, 1.0));

    // perspective: aspect 2 halves x, so (2, 1, -1) still reaches the right edge
    const mat4 P_wide = Perspective(Radians(90.0), 2.0, near_plane, far_plane);
    const v3 edge = project(P_wide, v3{2.0, 1.0, -1.0});
    assert(NearlyEqual(edge.x, 1.0));
    assert(NearlyEqual(edge.y, 1.0));

    // ToColumnMajor: 16 floats, index = col * 4 + row
    f32 gl[16];
    ToColumnMajor(V, gl);
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            assert(NearlyEqual(gl[4 * col + row], V.E[row][col]));
        }
    }
    assert(NearlyEqual(gl[1], V.E[1][0]));
    assert(NearlyEqual(gl[4], V.E[0][1]));

    // from_mat3: the rotation fills the top-left block, and the rest stays identity
    const mat3 rx = XRotation(0.4);
    const mat4 from_rx = ToMat4(rx);
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            assert(NearlyEqual(from_rx.E[row][col], rx.E[row][col]));
        }
    }
    assert(NearlyEqual(from_rx.E[3][3], 1.0));
    assert(NearlyEqual(from_rx.E[0][3], 0.0));
    assert(NearlyEqual(from_rx.E[3][0], 0.0));
    assert(same_vec(project(from_rx, v3{0.0, 1.0, 0.0}), v3{0.0, std::cos(0.4), std::sin(0.4)}));

    std::cout << "mat4 tests passed!\n";
    return 0;
}
