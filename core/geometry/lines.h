#pragma once
#include "core/math/math_utils.h"
#include "core/math/vec3.h"

#include <vector>

struct Segment {
    Vec3 a;
    Vec3 b;
};

// The 12 edges of an axis-aligned cube centred on the origin.
inline std::vector<Segment> cube_edges(Real half_size) {
    Vec3 corners[8];
    for (int i = 0; i < 8; ++i) {
        corners[i] = Vec3{
            (i & 1) ? half_size : -half_size,
            (i & 2) ? half_size : -half_size,
            (i & 4) ? half_size : -half_size
        };
    }

    std::vector<Segment> edges;
    for (int i = 0; i < 8; ++i) {
        for (int j = i + 1; j < 8; ++j) {
            const int differ = i ^ j;
            if (differ == 1 || differ == 2 || differ == 4) {
                edges.push_back(Segment{corners[i], corners[j]});
            }
        }
    }
    return edges;
}

// Lines parallel to the X and Z axes on the plane y, from -half_cells to +half_cells.
inline std::vector<Segment> ground_grid(int half_cells, Real spacing, Real y) {
    const Real extent = half_cells * spacing;
    std::vector<Segment> lines;

    for (int i = -half_cells; i <= half_cells; ++i) {
        const Real offset = i * spacing;
        lines.push_back(Segment{Vec3{-extent, y, offset}, Vec3{extent, y, offset}});
        lines.push_back(Segment{Vec3{offset, y, -extent}, Vec3{offset, y, extent}});
    }

    return lines;
}

// A line from the origin along direction.
inline Segment axis(Vec3 direction, Real length) {
    return Segment{Vec3{0.0, 0.0, 0.0}, direction * length};
}

// The shaft from tail to tip, followed by four lines that form the head.
inline std::vector<Segment> arrow(Vec3 tail, Vec3 tip, Real head_length, Real head_width) {
    const Vec3 direction = (tip - tail).normalized();
    const Vec3 base = tip - direction * head_length;

    Vec3 side = direction.cross(Vec3{0.0, 0.0, 1.0});
    if (side.length() < EPSILON) {
        side = direction.cross(Vec3{1.0, 0.0, 0.0});
    }
    side = side.normalized();
    const Vec3 up = direction.cross(side);

    return {
        Segment{tail, tip},
        Segment{tip, base + side * head_width},
        Segment{tip, base - side * head_width},
        Segment{tip, base + up * head_width},
        Segment{tip, base - up * head_width},
    };
}
