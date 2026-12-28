#include <cassert>
#include <initializer_list>
#include <stdio.h>

#include "core/math/math.h"

static bool same_mat(const mat3& a, const mat3& b) {
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (!NearlyEqual(a.E[row][col], b.E[row][col])) {
                return false;
            }
        }
    }
    return true;
}

int main() {
    // Identity
    mat3 I = Identity3();

    v3 v{1.0, 2.0, 3.0};
    v3 unchanged = I * v;

    assert(NearlyEqual(unchanged.x, 1.0));
    assert(NearlyEqual(unchanged.y, 2.0));
    assert(NearlyEqual(unchanged.z, 3.0));

    // Rotation around Z by 90 degrees
    mat3 R = ZRotation(Radians(90.0));

    v3 rotated = R * v3{1.0, 0.0, 0.0};

    assert(NearlyEqual(rotated.x, 0.0));
    assert(NearlyEqual(rotated.y, 1.0));
    assert(NearlyEqual(rotated.z, 0.0));

    // Rotation determinant should be 1
    assert(NearlyEqual(Determinant(R), 1.0));

    // Rotation transpose should equal its inverse
    mat3 inverse = Inverse(R);
    mat3 transpose = Transpose(R);

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            assert(NearlyEqual(
                inverse.E[row][col],
                transpose.E[row][col]
            ));
        }
    }

    // Matrix multiplied by its inverse should be identity
    mat3 product = R * inverse;

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            f64 expected = (row == col) ? 1.0 : 0.0;
            assert(NearlyEqual(product.E[row][col], expected));
        }
    }

    // from_axis_angle around z matches rotation_z, and a tilted axis gives a proper rotation
    for (f64 angle : {0.3, 1.4, 2.9}) {
        const mat3 by_axis = AxisAngle3(v3{0.0, 0.0, 1.0}, angle);
        const mat3 by_z = ZRotation(angle);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                assert(NearlyEqual(by_axis.E[row][col], by_z.E[row][col]));
            }
        }
    }

    const mat3 tilted = AxisAngle3(v3{1.0, 2.0, 3.0}, 1.1);
    const mat3 gram = Transpose(tilted) * tilted;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            assert(NearlyEqual(gram.E[row][col], (row == col) ? 1.0 : 0.0));
        }
    }
    assert(NearlyEqual(Determinant(tilted), 1.0));

    // from_columns stores its arguments as columns 0, 1, and 2
    const mat3 by_columns = FromColumns(
        v3{1.0, 2.0, 3.0},
        v3{4.0, 5.0, 6.0},
        v3{7.0, 8.0, 9.0}
    );
    assert(NearlyEqual(Column(by_columns, 0).x, 1.0));
    assert(NearlyEqual(Column(by_columns, 0).y, 2.0));
    assert(NearlyEqual(Column(by_columns, 0).z, 3.0));
    assert(NearlyEqual(by_columns.E[0][1], 4.0));
    assert(NearlyEqual(by_columns.E[1][2], 8.0));
    assert(NearlyEqual(by_columns.E[2][2], 9.0));

    // Matrix multiplication transforms each column of the right-hand matrix.
    // These non-symmetric matrices would expose a row/column mix-up.
    const mat3 A = FromColumns(
        v3{1.0, 2.0, 3.0},
        v3{4.0, 5.0, 6.0},
        v3{7.0, 8.0, 9.0}
    );
    const mat3 B = FromColumns(
        v3{1.0, 0.0, 2.0},
        v3{0.0, 1.0, 0.0},
        v3{2.0, 0.0, 1.0}
    );
    const mat3 expected_product = FromColumns(
        v3{15.0, 18.0, 21.0},
        v3{4.0, 5.0, 6.0},
        v3{9.0, 12.0, 15.0}
    );
    assert(same_mat(A * B, expected_product));
    assert(same_mat(I * A, A));
    assert(same_mat(A * I, A));
    assert(same_mat((A * B) * R, A * (B * R)));

    printf("mat3 tests passed!\n");
    return 0;
}
