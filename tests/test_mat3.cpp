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

    // from_axis_angle around z matches rotation_z, and a tilted axis gives a proper rotation
    for (Real angle : {0.3, 1.4, 2.9}) {
        const Mat3 by_axis = Mat3::from_axis_angle(Vec3{0.0, 0.0, 1.0}, angle);
        const Mat3 by_z = Mat3::rotation_z(angle);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                assert(nearly_equal(by_axis.at(row, col), by_z.at(row, col)));
            }
        }
    }

    const Mat3 tilted = Mat3::from_axis_angle(Vec3{1.0, 2.0, 3.0}, 1.1);
    const Mat3 gram = tilted.transpose() * tilted;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            assert(nearly_equal(gram.at(row, col), (row == col) ? 1.0 : 0.0));
        }
    }
    assert(nearly_equal(tilted.determinant(), 1.0));

    std::cout << "Mat3 tests passed!\n";
    return 0;
}
