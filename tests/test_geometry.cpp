#include <cassert>
#include <cmath>
#include <initializer_list>
#include <stdio.h>

#include "sim/render/camera.h"
#include "sim/render/shapes.h"

static bool same_vec(v3 a, v3 b) {
    return NearlyEqual(a.x, b.x) && NearlyEqual(a.y, b.y) && NearlyEqual(a.z, b.z);
}

static v3 transform_point(const mat4& M, v3 p) {
    return v3{
        M.E[0][0] * p.x + M.E[0][1] * p.y + M.E[0][2] * p.z + M.E[0][3],
        M.E[1][0] * p.x + M.E[1][1] * p.y + M.E[1][2] * p.z + M.E[1][3],
        M.E[2][0] * p.x + M.E[2][1] * p.y + M.E[2][2] * p.z + M.E[2][3]
    };
}

int main() {
    local_persist u8 memory[16 * 1024];
    arena Arena = MakeArena(memory, sizeof(memory));

    // Cube: 12 edges, each changing exactly one coordinate, with every corner at +-half
    const f64 half = 0.5;
    const segment_array edges = CubeEdges(&Arena, half);
    assert(edges.Count == 12);
    for (u32 e = 0; e < edges.Count; ++e) {
        const segment edge = edges.Segments[e];
        int changed = 0;
        changed += NearlyEqual(edge.A.x, edge.B.x) ? 0 : 1;
        changed += NearlyEqual(edge.A.y, edge.B.y) ? 0 : 1;
        changed += NearlyEqual(edge.A.z, edge.B.z) ? 0 : 1;
        assert(changed == 1);

        for (v3 corner : {edge.A, edge.B}) {
            assert(NearlyEqual(std::abs(corner.x), half));
            assert(NearlyEqual(std::abs(corner.y), half));
            assert(NearlyEqual(std::abs(corner.z), half));
        }
    }

    // Ground grid: 2 * (2n + 1) lines, all on the plane y = -1.5
    const segment_array grid = GroundGrid(&Arena, 5, 1.0, -1.5);
    assert(grid.Count == 22);
    for (u32 l = 0; l < grid.Count; ++l) {
        const segment line = grid.Segments[l];
        assert(NearlyEqual(line.A.y, -1.5));
        assert(NearlyEqual(line.B.y, -1.5));
    }

    // Axis: from the origin to direction * length
    const segment up_axis = AxisLine(v3{0.0, 1.0, 0.0}, 2.0);
    assert(same_vec(up_axis.A, v3{0.0, 0.0, 0.0}));
    assert(same_vec(up_axis.B, v3{0.0, 2.0, 0.0}));

    // Arrow: the shaft, then four head lines that start at the tip, end head_length back
    // along the shaft, and sit head_width away from it
    const v3 tail{0.0, 0.0, 0.0};
    const v3 tip{1.2, 0.6, 0.5};
    const f64 head_length = 0.3;
    const f64 head_width = 0.12;
    const segment_array parts = Arrow(&Arena, tail, tip, head_length, head_width);
    assert(parts.Count == 5);
    assert(same_vec(parts.Segments[0].A, tail));
    assert(same_vec(parts.Segments[0].B, tip));

    const v3 direction = Normalize(tip - tail);
    const v3 base = tip - direction * head_length;
    for (u32 i = 1; i < parts.Count; ++i) {
        assert(same_vec(parts.Segments[i].A, tip));
        assert(NearlyEqual(Inner(tip - parts.Segments[i].B, direction), head_length));
        assert(NearlyEqual(Length(parts.Segments[i].B - base), head_width));
    }

    // Camera: the eye maps to the origin, and the projection is the perspective matrix
    const camera Camera{
        v3{4.0, 3.0, 6.0}, v3{0.0, 0.0, 0.0}, v3{0.0, 1.0, 0.0},
        Radians(45.0), 800.0 / 600.0, 0.1, 100.0
    };
    assert(same_vec(transform_point(ViewMatrix(Camera), Camera.Eye), v3{0.0, 0.0, 0.0}));

    const mat4 expected = Perspective(Radians(45.0), 800.0 / 600.0, 0.1, 100.0);
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            assert(NearlyEqual(ProjectionMatrix(Camera).E[row][col], expected.E[row][col]));
        }
    }

    printf("Geometry tests passed!\n");
    return 0;
}
