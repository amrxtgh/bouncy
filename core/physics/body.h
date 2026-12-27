#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"

// A sandbox particle. Velocity is stored, unlike the Verlet `particle`,
// so that every integrator can work on the same data.
struct body
{
    v3 P;
    v3 dP;
    v3 ddP; // at the current P and dP, kept for drawing
    f64 Mass;
    f64 Radius;
};

// Same density for every body, so the radius grows with the cube root of the mass.
inline void
SetMass(body *Body, f64 Mass)
{
    Body->Mass = Mass;
    Body->Radius = 0.12 * cbrt(Mass);
}
