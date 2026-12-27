#include <cassert>
#include <iostream>

#include "core/math/math.h"

static bool same_vec(v3 a, v3 b) {
    return NearlyEqual(a.x, b.x) && NearlyEqual(a.y, b.y) && NearlyEqual(a.z, b.z);
}

static bool same_quat(quat a, quat b) {
    return NearlyEqual(a.w, b.w) && NearlyEqual(a.x, b.x)
        && NearlyEqual(a.y, b.y) && NearlyEqual(a.z, b.z);
}

int main() {
    const v3 v{1.0, 2.0, 3.0};
    const quat q = AxisAngleQuat(v3{0.0, 0.0, 1.0}, Radians(90.0));

    // Identity leaves a vector unchanged
    assert(same_vec(Rotate(IdentityQuat(), v), v));

    // 90 degrees around Z turns X into Y
    assert(same_vec(Rotate(q, v3{1.0, 0.0, 0.0}), v3{0.0, 1.0, 0.0}));

    // to_mat3 matches the matrix rotation
    const mat3 from_quat = ToMat3(q);
    const mat3 from_matrix = ZRotation(Radians(90.0));

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            assert(NearlyEqual(from_quat.E[row][col], from_matrix.E[row][col]));
        }
    }

    // q * conj(q) is identity
    assert(same_quat(q * Conjugate(q), IdentityQuat()));

    // Composition: (q2 * q1) rotates like q1 first, then q2
    const quat q1 = AxisAngleQuat(v3{1.0, 0.0, 0.0}, Radians(30.0));
    const quat q2 = AxisAngleQuat(v3{0.0, 1.0, 0.0}, Radians(70.0));
    assert(same_vec(Rotate(q2 * q1, v), Rotate(q2, Rotate(q1, v))));

    // -q gives the same rotation
    const quat negated{-q.w, -q.x, -q.y, -q.z};
    assert(same_vec(Rotate(negated, v), Rotate(q, v)));

    // Slerp hits both endpoints and the halfway angle
    const quat start = IdentityQuat();
    const quat end = q;
    const quat halfway = AxisAngleQuat(v3{0.0, 0.0, 1.0}, Radians(45.0));

    assert(same_quat(Slerp(start, end, 0.0), start));
    assert(same_quat(Slerp(start, end, 1.0), end));
    assert(same_quat(Slerp(start, end, 0.5), halfway));

    // Repeated multiplication drifts off unit length; normalized() fixes it
    const quat step{1.01, 0.1, 0.02, 0.0};
    quat acc = IdentityQuat();
    for (int i = 0; i < 200; ++i) {
        acc = acc * step;
    }
    assert(!NearlyEqual(Norm(acc), 1.0));
    assert(NearlyEqual(Norm(Normalize(acc)), 1.0));

    // from_mat3 keeps the rotation. The four rotations below hit each branch of the algorithm.
    const v3 probe{1.0, 2.0, 3.0};
    const mat3 rotations[] = {
        XRotation(Radians(30.0)),
        XRotation(Radians(150.0)),
        YRotation(Radians(150.0)),
        ZRotation(Radians(150.0)),
    };

    for (const mat3& R : rotations) {
        const quat from_R = QuatFromMat3(R);
        assert(NearlyEqual(Norm(from_R), 1.0));
        assert(same_vec(Rotate(from_R, probe), R * probe));

        const mat3 back = ToMat3(from_R);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                assert(NearlyEqual(back.E[row][col], R.E[row][col]));
            }
        }
    }

    // A composed rotation converts too
    const mat3 mixed = XRotation(Radians(40.0)) * ZRotation(Radians(120.0));
    assert(same_vec(Rotate(QuatFromMat3(mixed), probe), mixed * probe));

    // Quaternion -> matrix -> quaternion gives the same rotation
    const quat original = AxisAngleQuat(v3{1.0, 2.0, 3.0}, Radians(110.0));
    const quat recovered = QuatFromMat3(ToMat3(original));
    assert(same_vec(Rotate(recovered, probe), Rotate(original, probe)));

    std::cout << "Quat tests passed!\n";
    return 0;
}
