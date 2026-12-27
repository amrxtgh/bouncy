#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"

struct sphere
{
    v3 Center;
    f64 Radius;
};

// Returns P unchanged if it is outside, otherwise the nearest surface point.
inline v3
PushOutOfSphere(sphere Sphere, v3 P)
{
    v3 Result = P;

    v3 Offset = P - Sphere.Center;
    f64 Distance = Length(Offset);
    if(Distance < Sphere.Radius)
    {
        // At the centre there is no nearest direction, so pick up.
        v3 Direction = {0.0, 1.0, 0.0};
        if(Distance >= EPSILON)
        {
            Direction = Offset * (1.0 / Distance);
        }
        Result = Sphere.Center + Direction * Sphere.Radius;
    }

    return Result;
}
