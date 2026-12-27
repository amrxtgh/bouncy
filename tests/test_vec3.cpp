#include <cassert>
#include <iostream>

#include "core/math/math.h"

static bool same_vec(v3 a, v3 b) {
    return NearlyEqual(a.x, b.x) && NearlyEqual(a.y, b.y) && NearlyEqual(a.z, b.z);
}

int main() {
    const v3 a{1.0, 2.0, 3.0};
    const v3 b{4.0, 5.0, 6.0};

    // Dot product
    assert(NearlyEqual(Inner(a, b), 32.0));
    assert(NearlyEqual(Inner(v3{1.0, 0.0, 0.0}, v3{0.0, 1.0, 0.0}), 0.0));

    // Addition and subtraction
    assert(same_vec(a + b, v3{5.0, 7.0, 9.0}));
    assert(same_vec(b - a, v3{3.0, 3.0, 3.0}));

    // Scalar multiplication, on either side
    assert(same_vec(a * 2.0, v3{2.0, 4.0, 6.0}));
    assert(same_vec(2.0 * a, v3{2.0, 4.0, 6.0}));

    // Cross product
    const v3 x{1.0, 0.0, 0.0};
    const v3 y{0.0, 1.0, 0.0};
    assert(same_vec(Cross(x, y), v3{0.0, 0.0, 1.0}));
    assert(same_vec(Cross(a, b), v3{-3.0, 6.0, -3.0}));
    assert(same_vec(Cross(a, a), v3{0.0, 0.0, 0.0}));
    assert(same_vec(Cross(b, a), -1.0 * Cross(a, b)));
    assert(NearlyEqual(Inner(Cross(a, b), a), 0.0));
    assert(NearlyEqual(Inner(Cross(a, b), b), 0.0));

    // Length
    assert(NearlyEqual(Length(v3{3.0, 4.0, 0.0}), 5.0));
    assert(NearlyEqual(Length(v3{0.0, 0.0, 0.0}), 0.0));

    // Normalized
    const v3 unit = Normalize(v3{3.0, 4.0, 0.0});
    assert(same_vec(unit, v3{0.6, 0.8, 0.0}));
    assert(NearlyEqual(Length(unit), 1.0));
    assert(same_vec(Normalize(v3{0.0, 0.0, 0.0}), v3{0.0, 0.0, 0.0}));

    std::cout << "v3 tests passed!\n";
    return 0;
}
