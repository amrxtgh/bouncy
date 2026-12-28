#pragma once
#include "core/utils/types.h"
#include "core/collision/sphere.h"
#include "core/math/math.h"

// All points within Radius of the segment from A to B. With A equal to B it is a sphere.
struct capsule
{
    v3 A;
    v3 B;
    f64 Radius;
};

inline v3
NearestOnSegment(v3 A, v3 B, v3 P)
{
    v3 Along = B - A;
    f64 LengthSq = Inner(Along, Along);
    f64 t = (LengthSq > 0.0) ? Clamp(0.0, Inner(P - A, Along) / LengthSq, 1.0) : 0.0;
    return A + Along * t;
}

// Returns P unchanged if it is outside, otherwise the nearest surface point.
inline v3
PushOutOfCapsule(capsule Capsule, v3 P)
{
    return PushOutOfSphere({NearestOnSegment(Capsule.A, Capsule.B, P), Capsule.Radius}, P);
}
