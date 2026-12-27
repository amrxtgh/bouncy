#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"
#include "core/physics/body.h"

// Two spheres. Momentum is conserved, and the lighter body moves more.
inline void
CollideBodies(body *A, body *B, f64 Restitution, f64 RestSpeed)
{
    v3 Offset = B->P - A->P;
    f64 Distance = Length(Offset);
    f64 Overlap = A->Radius + B->Radius - Distance;
    if(Overlap > 0.0)
    {
        v3 Normal = {0.0, 1.0, 0.0};
        if(Distance >= EPSILON)
        {
            Normal = Offset * (1.0 / Distance);
        }

        f64 InverseA = 1.0 / A->Mass;
        f64 InverseB = 1.0 / B->Mass;
        f64 InverseSum = InverseA + InverseB;

        A->P = A->P - Normal * (Overlap * InverseA / InverseSum);
        B->P = B->P + Normal * (Overlap * InverseB / InverseSum);

        // Negative while they approach each other.
        f64 Speed = Inner(B->dP - A->dP, Normal);
        if(Speed < 0.0)
        {
            f64 E = (-Speed > RestSpeed) ? Restitution : 0.0;
            f64 Impulse = -(1.0 + E) * Speed / InverseSum;
            A->dP = A->dP - Normal * (Impulse * InverseA);
            B->dP = B->dP + Normal * (Impulse * InverseB);
        }
    }
}
