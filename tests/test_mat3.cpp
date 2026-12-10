
#include "../sim/math/math_utils.h"

#include <cassert>
#include <iostream>

int main() {
    // Test numeric conventions
    assert(nearly_equal(radians(180.0), PI));
    assert(nearly_equal(radians(90.0), PI / 2.0));

    std::cout << "Math utility tests passed!\n";

    return 0;
}

