#pragma once
#include "core/utils/types.h"
#include "core/math/vec3.h"

// Matrices are indexed E[Row][Column].

//
// mat3
//

struct mat3
{
    f64 E[3][3];
};

inline mat3
Identity3(void)
{
    mat3 Result = {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
    return Result;
}

inline v3
Column(mat3 A, u32 Index)
{
    v3 Result = {A.E[0][Index], A.E[1][Index], A.E[2][Index]};
    return Result;
}

inline mat3
FromColumns(v3 X, v3 Y, v3 Z)
{
    mat3 Result = {{{X.x, Y.x, Z.x},
                    {X.y, Y.y, Z.y},
                    {X.z, Y.z, Z.z}}};
    return Result;
}

inline v3
operator*(mat3 A, v3 V)
{
    return Column(A, 0) * V.x + Column(A, 1) * V.y + Column(A, 2) * V.z;
}

inline mat3
operator*(mat3 A, mat3 B)
{
    return FromColumns(A * Column(B, 0), A * Column(B, 1), A * Column(B, 2));
}

inline mat3
Transpose(mat3 A)
{
    mat3 Result = {};
    for(u32 Row = 0; Row < 3; ++Row)
    {
        for(u32 Col = 0; Col < 3; ++Col)
        {
            Result.E[Row][Col] = A.E[Col][Row];
        }
    }
    return Result;
}

inline f64
Determinant(mat3 A)
{
    return Inner(Column(A, 0), Cross(Column(A, 1), Column(A, 2)));
}

inline mat3
Inverse(mat3 A)
{
    f64 Det = Determinant(A);
    Assert(fabs(Det) > EPSILON);

    // The rows of the inverse are the cross products of the columns.
    v3 X = Column(A, 0);
    v3 Y = Column(A, 1);
    v3 Z = Column(A, 2);
    mat3 Result = Transpose(FromColumns(Cross(Y, Z) * (1.0 / Det),
                                        Cross(Z, X) * (1.0 / Det),
                                        Cross(X, Y) * (1.0 / Det)));
    return Result;
}

// Rodrigues' formula: R = cos(t) I + (1 - cos(t)) a aT + sin(t) [a]x
inline mat3
AxisAngle3(v3 Axis, f64 Angle)
{
    v3 a = Normalize(Axis);
    f64 c = cos(Angle);
    f64 s = sin(Angle);
    f64 t = 1.0 - c;

    mat3 Result =
    {{
        {t*a.x*a.x + c,     t*a.x*a.y - s*a.z, t*a.x*a.z + s*a.y},
        {t*a.x*a.y + s*a.z, t*a.y*a.y + c,     t*a.y*a.z - s*a.x},
        {t*a.x*a.z - s*a.y, t*a.y*a.z + s*a.x, t*a.z*a.z + c},
    }};
    return Result;
}

inline mat3
XRotation(f64 Angle)
{
    f64 c = cos(Angle);
    f64 s = sin(Angle);
    mat3 Result = {{{1, 0, 0}, {0, c, -s}, {0, s, c}}};
    return Result;
}

inline mat3
YRotation(f64 Angle)
{
    f64 c = cos(Angle);
    f64 s = sin(Angle);
    mat3 Result = {{{c, 0, s}, {0, 1, 0}, {-s, 0, c}}};
    return Result;
}

inline mat3
ZRotation(f64 Angle)
{
    f64 c = cos(Angle);
    f64 s = sin(Angle);
    mat3 Result = {{{c, -s, 0}, {s, c, 0}, {0, 0, 1}}};
    return Result;
}
