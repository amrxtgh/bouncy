#pragma once
#include "core/utils/types.h"

// A unit mass on a damped spring along one axis, pulled toward an anchor.
struct spring
{
    f64 P;
    f64 dP;
    f64 Stiffness;
    f64 Damping;
};

// Semi-implicit Euler: update the velocity first, then move with the new velocity.
inline void
StepSpring(spring *Spring, f64 AnchorP, f64 dt)
{
    f64 ddP = Spring->Stiffness * (AnchorP - Spring->P) - Spring->Damping * Spring->dP;
    Spring->dP += ddP * dt;
    Spring->P += Spring->dP * dt;
}
