#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"
#include "core/physics/body.h"

struct box
{
    v3 Min;
    v3 Max;
};

// One axis of the bounce. Impacts slower than RestSpeed stop, so bodies can lie still.
inline void
BounceAxis(f64 *P, f64 *V, f64 Min, f64 Max, f64 Restitution, f64 RestSpeed)
{
    b32 HitMin = (*P < Min);
    b32 HitMax = (*P > Max);
    if(HitMin || HitMax)
    {
        *P = HitMin ? Min : Max;
        b32 Outward = HitMin ? (*V < 0.0) : (*V > 0.0);
        if(Outward)
        {
            *V = (fabs(*V) > RestSpeed) ? -*V * Restitution : 0.0;
        }
    }
}

// Keeps the whole body inside the box.
inline void
BounceInBox(box Box, body *Body, f64 Restitution, f64 RestSpeed)
{
    f64 R = Body->Radius;
    BounceAxis(&Body->P.x, &Body->dP.x, Box.Min.x + R, Box.Max.x - R, Restitution, RestSpeed);
    BounceAxis(&Body->P.y, &Body->dP.y, Box.Min.y + R, Box.Max.y - R, Restitution, RestSpeed);
    BounceAxis(&Body->P.z, &Body->dP.z, Box.Min.z + R, Box.Max.z - R, Restitution, RestSpeed);
}
