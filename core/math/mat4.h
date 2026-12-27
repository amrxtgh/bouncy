#pragma once
#include "core/utils/types.h"
#include "core/math/mat3.h"
#include "core/math/vec3.h"

//
// mat4
//

struct mat4
{
    f64 E[4][4];
};

inline mat4
Identity4(void)
{
    mat4 Result = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};
    return Result;
}

inline mat4
operator*(mat4 A, mat4 B)
{
    mat4 Result = {};
    for(u32 Row = 0; Row < 4; ++Row)
    {
        for(u32 Col = 0; Col < 4; ++Col)
        {
            for(u32 K = 0; K < 4; ++K)
            {
                Result.E[Row][Col] += A.E[Row][K] * B.E[K][Col];
            }
        }
    }
    return Result;
}

// The rotation goes in the top-left block. The translation stays zero.
inline mat4
ToMat4(mat3 R)
{
    mat4 Result = Identity4();
    for(u32 Row = 0; Row < 3; ++Row)
    {
        for(u32 Col = 0; Col < 3; ++Col)
        {
            Result.E[Row][Col] = R.E[Row][Col];
        }
    }
    return Result;
}

// FovY is in radians. Maps the view frustum to the clip cube, -1..1 on each axis.
inline mat4
Perspective(f64 FovY, f64 Aspect, f64 Near, f64 Far)
{
    Assert((Aspect > 0.0) && (Near > 0.0) && (Far > Near));

    f64 f = 1.0 / tan(FovY / 2.0);

    mat4 Result = {};
    Result.E[0][0] = f / Aspect;
    Result.E[1][1] = f;
    Result.E[2][2] = (Far + Near) / (Near - Far);
    Result.E[2][3] = 2.0 * Far * Near / (Near - Far);
    Result.E[3][2] = -1.0;
    return Result;
}

// World to eye space: the camera sits at Eye and looks at Target.
inline mat4
LookAt(v3 Eye, v3 Target, v3 Up)
{
    v3 Forward = Normalize(Target - Eye);
    v3 Side = Normalize(Cross(Forward, Up));
    Assert((Length(Forward) > EPSILON) && (Length(Side) > EPSILON));
    v3 TrueUp = Cross(Side, Forward);

    mat4 Result =
    {{
        { Side.x,     Side.y,     Side.z,    -Inner(Side, Eye)},
        { TrueUp.x,   TrueUp.y,   TrueUp.z,  -Inner(TrueUp, Eye)},
        {-Forward.x, -Forward.y, -Forward.z,  Inner(Forward, Eye)},
        { 0,          0,          0,          1},
    }};
    return Result;
}

// 16 floats in column-major order, for glUniformMatrix4fv with transpose off.
inline void
ToColumnMajor(mat4 A, f32 *Out)
{
    for(u32 Col = 0; Col < 4; ++Col)
    {
        for(u32 Row = 0; Row < 4; ++Row)
        {
            Out[4*Col + Row] = (f32)A.E[Row][Col];
        }
    }
}
