#pragma once
#include "core/utils/types.h"

// Plain structs and free functions.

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
