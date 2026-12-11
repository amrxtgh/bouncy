#include "core/math/vec3.h"
#include "core/math/math_utils.h"

#include <cassert>
#include <iostream>

static bool same_vec(Vec3 a, Vec3 b) {
    return nearly_equal(a.x, b.x) && nearly_equal(a.y, b.y) && nearly_equal(a.z, b.z);
}

int main() {
    const Vec3 a{1.0, 2.0, 3.0};
    const Vec3 b{4.0, 5.0, 6.0};

    // Dot product
    assert(nearly_equal(a.dot(b), 32.0));
    assert(nearly_equal(Vec3{1.0, 0.0, 0.0}.dot(Vec3{0.0, 1.0, 0.0}), 0.0));

    // Addition and subtraction
    assert(same_vec(a + b, Vec3{5.0, 7.0, 9.0}));
    assert(same_vec(b - a, Vec3{3.0, 3.0, 3.0}));

    // Scalar multiplication, on either side
    assert(same_vec(a * 2.0, Vec3{2.0, 4.0, 6.0}));
    assert(same_vec(2.0 * a, Vec3{2.0, 4.0, 6.0}));

    // Cross product
    const Vec3 x{1.0, 0.0, 0.0};
    const Vec3 y{0.0, 1.0, 0.0};
    assert(same_vec(x.cross(y), Vec3{0.0, 0.0, 1.0}));
    assert(same_vec(a.cross(b), Vec3{-3.0, 6.0, -3.0}));
    assert(same_vec(a.cross(a), Vec3{0.0, 0.0, 0.0}));
    assert(same_vec(b.cross(a), -1.0 * a.cross(b)));
    assert(nearly_equal(a.cross(b).dot(a), 0.0));
    assert(nearly_equal(a.cross(b).dot(b), 0.0));

    // Length
    assert(nearly_equal(Vec3{3.0, 4.0, 0.0}.length(), 5.0));
    assert(nearly_equal(Vec3{0.0, 0.0, 0.0}.length(), 0.0));

    // Normalized
    const Vec3 unit = Vec3{3.0, 4.0, 0.0}.normalized();
    assert(same_vec(unit, Vec3{0.6, 0.8, 0.0}));
    assert(nearly_equal(unit.length(), 1.0));
    assert(same_vec(Vec3{0.0, 0.0, 0.0}.normalized(), Vec3{0.0, 0.0, 0.0}));

    std::cout << "Vec3 tests passed!\n";
    return 0;
}
