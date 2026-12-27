#pragma once
#include "core/utils/types.h"
#include "core/physics/body.h"
#include "core/physics/forces.h"

enum integrator
{
    Integrator_Euler,
    Integrator_SemiImplicit,
    Integrator_Verlet,
    Integrator_RK4,

    Integrator_Count,
};

inline const char *
IntegratorName(integrator Integrator)
{
    const char *Names[Integrator_Count] = {"explicit Euler", "semi-implicit Euler", "velocity Verlet", "RK4"};
    return Names[Integrator];
}

// Moves the body forward by dt and leaves ddP matching the new state.
inline void
IntegrateBody(integrator Integrator, body *Body, forces *Forces, f64 dt)
{
    v3 P = Body->P;
    v3 V = Body->dP;
    f64 M = Body->Mass;
    v3 A = AccelerationAt(Forces, P, V, M);

    switch(Integrator)
    {
        // Position moves with the old velocity.
        case Integrator_Euler:
        {
            Body->P = P + V * dt;
            Body->dP = V + A * dt;
        } break;

        // Velocity first, then position moves with the new velocity.
        case Integrator_SemiImplicit:
        {
            Body->dP = V + A * dt;
            Body->P = P + Body->dP * dt;
        } break;

        // Velocity uses the average of the accelerations at both ends.
        case Integrator_Verlet:
        {
            Body->P = P + V * dt + A * (0.5 * dt * dt);
            v3 NewA = AccelerationAt(Forces, Body->P, V + A * dt, M);
            Body->dP = V + (A + NewA) * (0.5 * dt);
        } break;

        // Four samples across the step, weighted 1 2 2 1.
        case Integrator_RK4:
        {
            f64 Half = 0.5 * dt;
            v3 V2 = V + A * Half;
            v3 A2 = AccelerationAt(Forces, P + V * Half, V2, M);
            v3 V3 = V + A2 * Half;
            v3 A3 = AccelerationAt(Forces, P + V2 * Half, V3, M);
            v3 V4 = V + A3 * dt;
            v3 A4 = AccelerationAt(Forces, P + V3 * dt, V4, M);

            Body->P = P + (V + (V2 + V3) * 2.0 + V4) * (dt / 6.0);
            Body->dP = V + (A + (A2 + A3) * 2.0 + A4) * (dt / 6.0);
        } break;

        case Integrator_Count: break;
    }

    Body->ddP = AccelerationAt(Forces, Body->P, Body->dP, M);
}
