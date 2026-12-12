#pragma once
#include <cassert>
#include <cmath>
#include "math_utils.h"
#include "vec3.h"

// it is a 3x3 matrix that rotates and transforms vectors 
struct Mat3 {
    Real m[9]{};

    // callers can change the matrix
    Real& at(int row, int col) { return m[col * 3 + row]; }
    // callers can only read it 
    const Real& at(int row, int col) const { return m[col * 3 + row]; }

    // Identity matrix
    static Mat3 identity() { return Mat3{{1, 0, 0, 0, 1, 0, 0, 0, 1}}; }

    // Small helper for the transformation of vector by matrix
    Vec3 column(int col) const { return Vec3{at(0, col), at(1, col), at(2, col)}; }
    

    // Matrix multiplied by vector
    Vec3 operator*(const Vec3 &v) const { return column(0) * v.x + column(1) * v.y + column(2) * v.z; }

    static Mat3 from_columns(const Vec3 &c0, Vec3 &c1, Vec3 &c2) {
    
    }
    Mat3 operator*(const Mat3 &B) const
    {
        Mat3 result{};

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                for (int k = 0; k < 3; ++k) {
                    result.at(row, col) +=
                        at(row, k) * B.at(k, col);
                }
            }
        }

        return result;
    }

    // 4. Transpose
    Mat3 transpose() const {
        Mat3 result{};

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                result.at(row, col) = at(col, row);
            }
        }

        return result;
    }

    // 5. Determinant
    Real determinant() const {
        const Real a = at(0, 0);
        const Real b = at(0, 1);
        const Real c = at(0, 2);

        const Real d = at(1, 0);
        const Real e = at(1, 1);
        const Real f = at(1, 2);

        const Real g = at(2, 0);
        const Real h = at(2, 1);
        const Real i = at(2, 2);

        return a * (e * i - f * h)
             - b * (d * i - f * g)
             + c * (d * h - e * g);
    }

    // 6. Inverse
    Mat3 inverse() const {
        const Real a = at(0, 0);
        const Real b = at(0, 1);
        const Real c = at(0, 2);

        const Real d = at(1, 0);
        const Real e = at(1, 1);
        const Real f = at(1, 2);

        const Real g = at(2, 0);
        const Real h = at(2, 1);
        const Real i = at(2, 2);

        const Real det = determinant();

        assert(std::abs(det) > EPSILON);

        Mat3 result{};

        result.at(0, 0) =  (e * i - f * h) / det;
        result.at(0, 1) =  (c * h - b * i) / det;
        result.at(0, 2) =  (b * f - c * e) / det;

        result.at(1, 0) =  (f * g - d * i) / det;
        result.at(1, 1) =  (a * i - c * g) / det;
        result.at(1, 2) =  (c * d - a * f) / det;

        result.at(2, 0) =  (d * h - e * g) / det;
        result.at(2, 1) =  (b * g - a * h) / det;
        result.at(2, 2) =  (a * e - b * d) / det;

        return result;
    }

    // Rotation by angle around any axis (Rodrigues' formula):
    // R = cos(t) I + (1 - cos(t)) a aT + sin(t) [a]x
    static Mat3 from_axis_angle(Vec3 axis, Real angle) {
        const Vec3 a = axis.normalized();
        const Real c = std::cos(angle);
        const Real s = std::sin(angle);
        const Real t = 1.0 - c;

        Mat3 result{};

        result.at(0, 0) = t * a.x * a.x + c;
        result.at(0, 1) = t * a.x * a.y - s * a.z;
        result.at(0, 2) = t * a.x * a.z + s * a.y;
        result.at(1, 0) = t * a.x * a.y + s * a.z;
        result.at(1, 1) = t * a.y * a.y + c;
        result.at(1, 2) = t * a.y * a.z - s * a.x;
        result.at(2, 0) = t * a.x * a.z - s * a.y;
        result.at(2, 1) = t * a.y * a.z + s * a.x;
        result.at(2, 2) = t * a.z * a.z + c;

        return result;
    }

    // 7. Rotation around X axis
    static Mat3 rotation_x(Real angle) {
        const Real c = std::cos(angle);
        const Real s = std::sin(angle);

        Mat3 result = identity();

        result.at(1, 1) = c;
        result.at(1, 2) = -s;
        result.at(2, 1) = s;
        result.at(2, 2) = c;

        return result;
    }

    // 8. Rotation around Y axis
    static Mat3 rotation_y(Real angle) {
        const Real c = std::cos(angle);
        const Real s = std::sin(angle);

        Mat3 result = identity();

        result.at(0, 0) = c;
        result.at(0, 2) = s;
        result.at(2, 0) = -s;
        result.at(2, 2) = c;

        return result;
    }

    // 9. Rotation around Z axis
    static Mat3 rotation_z(Real angle) {
        const Real c = std::cos(angle);
        const Real s = std::sin(angle);

        Mat3 result = identity();

        result.at(0, 0) = c;
        result.at(0, 1) = -s;
        result.at(1, 0) = s;
        result.at(1, 1) = c;

        return result;
    }
};

