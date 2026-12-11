#pragma once
#include "math_utils.h"
#include "mat3.h"
#include "vec3.h"

#include <cmath>

struct Quat {
    Real w;
    Real x;
    Real y;
    Real z;

    static Quat identity() {
        return Quat{1.0, 0.0, 0.0, 0.0};
    }

    static Quat from_axis_angle(Vec3 axis, Real angle) {
        const Vec3 n = axis.normalized();
        const Real half = angle / 2.0;
        const Real s = std::sin(half);
        return Quat{std::cos(half), n.x*s, n.y*s, n.z*s};
    }

    Quat operator*(const Quat& b) const {
        return Quat{
            w*b.w - x*b.x - y*b.y - z*b.z,
            w*b.x + x*b.w + y*b.z - z*b.y,
            w*b.y - x*b.z + y*b.w + z*b.x,
            w*b.z + x*b.y - y*b.x + z*b.w
        };
    }

    Quat conjugate() const {
        return Quat{w, -x, -y, -z};
    }

    Real norm() const {
        return std::sqrt(w*w + x*x + y*y + z*z);
    }

    Quat normalized() const {
        const Real n = norm();
        if (n < EPSILON) {
            return identity();
        }
        return Quat{w/n, x/n, y/n, z/n};
    }

    Vec3 rotate(Vec3 v) const {
        const Quat p{0.0, v.x, v.y, v.z};
        const Quat r = (*this) * p * conjugate();
        return Vec3{r.x, r.y, r.z};
    }

    Mat3 to_mat3() const {
        const Vec3 cols[3] = {
            rotate(Vec3{1.0, 0.0, 0.0}),
            rotate(Vec3{0.0, 1.0, 0.0}),
            rotate(Vec3{0.0, 0.0, 1.0})
        };

        Mat3 result{};
        for (int col = 0; col < 3; ++col) {
            result.at(0, col) = cols[col].x;
            result.at(1, col) = cols[col].y;
            result.at(2, col) = cols[col].z;
        }

        return result;
    }

    // Shepperd's method: pick the largest of trace and the diagonal entries,
    // so the square root and division stay well-conditioned.
    static Quat from_mat3(const Mat3& R) {
        const Real trace = R.at(0, 0) + R.at(1, 1) + R.at(2, 2);

        if (trace > 0.0) {
            const Real s = std::sqrt(trace + 1.0) * 2.0;
            return Quat{
                0.25 * s,
                (R.at(2, 1) - R.at(1, 2)) / s,
                (R.at(0, 2) - R.at(2, 0)) / s,
                (R.at(1, 0) - R.at(0, 1)) / s
            };
        }

        if (R.at(0, 0) > R.at(1, 1) && R.at(0, 0) > R.at(2, 2)) {
            const Real s = std::sqrt(1.0 + R.at(0, 0) - R.at(1, 1) - R.at(2, 2)) * 2.0;
            return Quat{
                (R.at(2, 1) - R.at(1, 2)) / s,
                0.25 * s,
                (R.at(0, 1) + R.at(1, 0)) / s,
                (R.at(0, 2) + R.at(2, 0)) / s
            };
        }

        if (R.at(1, 1) > R.at(2, 2)) {
            const Real s = std::sqrt(1.0 + R.at(1, 1) - R.at(0, 0) - R.at(2, 2)) * 2.0;
            return Quat{
                (R.at(0, 2) - R.at(2, 0)) / s,
                (R.at(0, 1) + R.at(1, 0)) / s,
                0.25 * s,
                (R.at(1, 2) + R.at(2, 1)) / s
            };
        }

        const Real s = std::sqrt(1.0 + R.at(2, 2) - R.at(0, 0) - R.at(1, 1)) * 2.0;
        return Quat{
            (R.at(1, 0) - R.at(0, 1)) / s,
            (R.at(0, 2) + R.at(2, 0)) / s,
            (R.at(1, 2) + R.at(2, 1)) / s,
            0.25 * s
        };
    }

    static Quat slerp(Quat a, Quat b, Real t) {
        Real d = a.w*b.w + a.x*b.x + a.y*b.y + a.z*b.z;

        if (d < 0.0) {
            b = Quat{-b.w, -b.x, -b.y, -b.z};
            d = -d;
        }

        if (d > 1.0 - EPSILON) {
            Quat lerped{
                a.w + t*(b.w - a.w),
                a.x + t*(b.x - a.x),
                a.y + t*(b.y - a.y),
                a.z + t*(b.z - a.z)
            };
            return lerped.normalized();
        }

        const Real theta = std::acos(d);
        const Real sa = std::sin((1.0 - t) * theta) / std::sin(theta);
        const Real sb = std::sin(t * theta) / std::sin(theta);

        return Quat{
            sa*a.w + sb*b.w,
            sa*a.x + sb*b.x,
            sa*a.y + sb*b.y,
            sa*a.z + sb*b.z
        };
    }
};
