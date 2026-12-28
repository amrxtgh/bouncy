#pragma once
#include "core/utils/types.h"
#include "core/math/mat3.h"
#include "core/math/vec3.h"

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

// A unit vector at right angles to the unit vector A.
inline v3
AnyPerpendicular(v3 A)
{
    v3 Other = (fabs(A.x) < 0.9) ? v3{1.0, 0.0, 0.0} : v3{0.0, 1.0, 0.0};
    return Normalize(Cross(A, Other));
}

// The shortest rotation that turns the unit vector A into the unit vector B.
inline quat
RotationBetween(v3 A, v3 B)
{
    quat Result;

    f64 d = Inner(A, B);
    if(d < -1.0 + 1e-9)
    {
        // Opposite vectors: half a turn about any axis at right angles.
        v3 Axis = AnyPerpendicular(A);
        Result = {0.0, Axis.x, Axis.y, Axis.z};
    }
    else
    {
        // (1 + cos t, sin t * axis) points the same way as (cos t/2, sin t/2 * axis).
        v3 c = Cross(A, B);
        Result = Normalize(quat{1.0 + d, c.x, c.y, c.z});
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
