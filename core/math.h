#pragma once
#include "core/base.h"

// Plain structs and free functions. Matrices are indexed E[Row][Column].

//
// v3
//

struct v3
{
    f64 x, y, z;
};

inline v3 operator+(v3 A, v3 B) {return {A.x + B.x, A.y + B.y, A.z + B.z};}
inline v3 operator-(v3 A, v3 B) {return {A.x - B.x, A.y - B.y, A.z - B.z};}
inline v3 operator*(v3 A, f64 S) {return {A.x * S, A.y * S, A.z * S};}
inline v3 operator*(f64 S, v3 A) {return A * S;}

inline f64 Inner(v3 A, v3 B) {return A.x*B.x + A.y*B.y + A.z*B.z;}
inline f64 Length(v3 A) {return sqrt(Inner(A, A));}
inline v3 Cross(v3 A, v3 B) {return {A.y*B.z - A.z*B.y, A.z*B.x - A.x*B.z, A.x*B.y - A.y*B.x};}

// A vector too short to have a direction becomes zero.
inline v3
Normalize(v3 A)
{
    v3 Result = {};
    f64 Len = Length(A);
    if(Len >= EPSILON)
    {
        Result = A * (1.0 / Len);
    }
    return Result;
}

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

//
// quat
//

struct quat
{
    f64 w, x, y, z;
};

inline quat
IdentityQuat(void)
{
    quat Result = {1.0, 0.0, 0.0, 0.0};
    return Result;
}

inline quat
AxisAngleQuat(v3 Axis, f64 Angle)
{
    v3 n = Normalize(Axis);
    f64 s = sin(Angle / 2.0);
    quat Result = {cos(Angle / 2.0), n.x*s, n.y*s, n.z*s};
    return Result;
}

inline quat
operator*(quat A, quat B)
{
    quat Result =
    {
        A.w*B.w - A.x*B.x - A.y*B.y - A.z*B.z,
        A.w*B.x + A.x*B.w + A.y*B.z - A.z*B.y,
        A.w*B.y - A.x*B.z + A.y*B.w + A.z*B.x,
        A.w*B.z + A.x*B.y - A.y*B.x + A.z*B.w,
    };
    return Result;
}

inline quat Conjugate(quat A) {return {A.w, -A.x, -A.y, -A.z};}
inline f64 Inner(quat A, quat B) {return A.w*B.w + A.x*B.x + A.y*B.y + A.z*B.z;}
inline f64 Norm(quat A) {return sqrt(Inner(A, A));}

inline quat
Normalize(quat A)
{
    quat Result = IdentityQuat();
    f64 n = Norm(A);
    if(n >= EPSILON)
    {
        Result = {A.w/n, A.x/n, A.y/n, A.z/n};
    }
    return Result;
}

inline v3
Rotate(quat Q, v3 V)
{
    quat R = Q * quat{0.0, V.x, V.y, V.z} * Conjugate(Q);
    v3 Result = {R.x, R.y, R.z};
    return Result;
}

inline mat3
ToMat3(quat Q)
{
    return FromColumns(Rotate(Q, v3{1.0, 0.0, 0.0}),
                       Rotate(Q, v3{0.0, 1.0, 0.0}),
                       Rotate(Q, v3{0.0, 0.0, 1.0}));
}

// Shepperd's method: pick the largest of the trace and the diagonal entries,
// so the square root and division stay well-conditioned.
inline quat
QuatFromMat3(mat3 R)
{
    quat Result;

    f64 m00 = R.E[0][0];
    f64 m11 = R.E[1][1];
    f64 m22 = R.E[2][2];
    f64 Trace = m00 + m11 + m22;

    if(Trace > 0.0)
    {
        f64 s = sqrt(Trace + 1.0) * 2.0;
        Result = {0.25 * s,
                  (R.E[2][1] - R.E[1][2]) / s,
                  (R.E[0][2] - R.E[2][0]) / s,
                  (R.E[1][0] - R.E[0][1]) / s};
    }
    else if((m00 > m11) && (m00 > m22))
    {
        f64 s = sqrt(1.0 + m00 - m11 - m22) * 2.0;
        Result = {(R.E[2][1] - R.E[1][2]) / s,
                  0.25 * s,
                  (R.E[0][1] + R.E[1][0]) / s,
                  (R.E[0][2] + R.E[2][0]) / s};
    }
    else if(m11 > m22)
    {
        f64 s = sqrt(1.0 + m11 - m00 - m22) * 2.0;
        Result = {(R.E[0][2] - R.E[2][0]) / s,
                  (R.E[0][1] + R.E[1][0]) / s,
                  0.25 * s,
                  (R.E[1][2] + R.E[2][1]) / s};
    }
    else
    {
        f64 s = sqrt(1.0 + m22 - m00 - m11) * 2.0;
        Result = {(R.E[1][0] - R.E[0][1]) / s,
                  (R.E[0][2] + R.E[2][0]) / s,
                  (R.E[1][2] + R.E[2][1]) / s,
                  0.25 * s};
    }

    return Result;
}

inline quat
Slerp(quat A, quat B, f64 t)
{
    quat Result;

    f64 d = Inner(A, B);
    if(d < 0.0)
    {
        B = {-B.w, -B.x, -B.y, -B.z};
        d = -d;
    }

    if(d > 1.0 - EPSILON)
    {
        Result = Normalize(quat{A.w + t*(B.w - A.w),
                                A.x + t*(B.x - A.x),
                                A.y + t*(B.y - A.y),
                                A.z + t*(B.z - A.z)});
    }
    else
    {
        f64 Theta = acos(d);
        f64 sa = sin((1.0 - t) * Theta) / sin(Theta);
        f64 sb = sin(t * Theta) / sin(Theta);
        Result = {sa*A.w + sb*B.w, sa*A.x + sb*B.x, sa*A.y + sb*B.y, sa*A.z + sb*B.z};
    }

    return Result;
}
