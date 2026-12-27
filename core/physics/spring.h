#pragma once
#include "core/base.h"

// A unit mass on a damped spring along one axis, pulled toward an anchor.
struct spring
{
    Real P;
    Real dP;
    Real Stiffness;
    Real Damping;
};

// Semi-implicit Euler: update the velocity first, then move with the new velocity.
inline void
StepSpring(spring *Spring, Real AnchorP, Real dt)
{
    Real ddP = Spring->Stiffness * (AnchorP - Spring->P) - Spring->Damping * Spring->dP;
    Spring->dP += ddP * dt;
    Spring->P += Spring->dP * dt;
}
