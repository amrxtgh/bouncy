#pragma once
#include "core/utils/types.h"
#include "core/math/mat3.h"
#include "core/math/mat4.h"
#include "core/math/quat.h"
#include "core/math/vec3.h"

//
// transform: scale, then rotate, then move
//

struct transform
{
    v3 P;
    quat R;
    v3 S;
};

inline transform
IdentityTransform(void)
{
    transform Result = {{0.0, 0.0, 0.0}, IdentityQuat(), {1.0, 1.0, 1.0}};
    return Result;
}

inline mat4
ToMat4(transform T)
{
    mat3 R = ToMat3(T.R);
    mat4 Result = ToMat4(FromColumns(Column(R, 0) * T.S.x, Column(R, 1) * T.S.y, Column(R, 2) * T.S.z));
    Result.E[0][3] = T.P.x;
    Result.E[1][3] = T.P.y;
    Result.E[2][3] = T.P.z;
    return Result;
}

// The rotation of a matrix that also moves and scales.
inline quat
RotationOf(mat4 A)
{
    v3 X = Normalize(v3{A.E[0][0], A.E[1][0], A.E[2][0]});
    v3 Y = Normalize(v3{A.E[0][1], A.E[1][1], A.E[2][1]});
    v3 Z = Normalize(v3{A.E[0][2], A.E[1][2], A.E[2][2]});
    return Normalize(QuatFromMat3(FromColumns(X, Y, Z)));
}
