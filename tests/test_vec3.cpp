#include "sim/math/math_utils.h"
#include "sim/math/vec3.h"
#include <cassert>
#include <iostream>

int main() {
    Vec3 a{1.0, 2.0, 3.0};
    Vec3 b{4.0, 5.0, 6.0};

    Real result = a.dot(b);

    assert(nearly_equal(result, 32.0));

    std::cout << "Dot product: " << result << '\n';
    std::cout << "Math tests passed!\n";

    return 0;
}
