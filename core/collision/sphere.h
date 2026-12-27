#pragma once
#include "core/base.h"
#include "core/math/vec3.h"

struct sphere
{
    Vec3 Center;
    Real Radius;
};

// Returns P unchanged if it is outside, otherwise the nearest surface point.
inline Vec3
PushOutOfSphere(sphere Sphere, Vec3 P)
{
    Vec3 Result = P;

    Vec3 Offset = P - Sphere.Center;
    Real Distance = Offset.length();
    if(Distance < Sphere.Radius)
    {
        // At the centre there is no nearest direction, so pick up.
        Vec3 Direction = {0.0, 1.0, 0.0};
        if(Distance >= EPSILON)
        {
            Direction = Offset * (1.0 / Distance);
        }
        Result = Sphere.Center + Direction * Sphere.Radius;
    }

    return Result;
}
