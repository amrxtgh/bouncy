#include "core/math/mat3.h"
#include "core/math/math_utils.h"

#include <cassert>
#include <iostream>

int main() {
    // Identity
    Mat3 I = Mat3::identity();

    Vec3 v{1.0, 2.0, 3.0};
    Vec3 unchanged = I * v;

    assert(nearly_equal(unchanged.x, 1.0));
    assert(nearly_equal(unchanged.y, 2.0));
    assert(nearly_equal(unchanged.z, 3.0));

    // Rotation around Z by 90 degrees
    Mat3 R = Mat3::rotation_z(radians(90.0));

    Vec3 rotated = R * Vec3{1.0, 0.0, 0.0};

    assert(nearly_equal(rotated.x, 0.0));
    assert(nearly_equal(rotated.y, 1.0));
    assert(nearly_equal(rotated.z, 0.0));

    // Rotation determinant should be 1
    assert(nearly_equal(R.determinant(), 1.0));

    // Rotation transpose should equal its inverse
    Mat3 inverse = R.inverse();
    Mat3 transpose = R.transpose();

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            assert(nearly_equal(
                inverse.at(row, col),
                transpose.at(row, col)
            ));
        }
    }

    // Matrix multiplied by its inverse should be identity
    Mat3 product = R * inverse;

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            Real expected = (row == col) ? 1.0 : 0.0;
            assert(nearly_equal(product.at(row, col), expected));
        }
    }

    std::cout << "Mat3 tests passed!\n";
    return 0;
}
