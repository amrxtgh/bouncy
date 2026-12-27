#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"

// A Verlet particle: velocity is implied by the current and previous positions.
struct particle
{
    v3 P;
    v3 OldP;
};

// Damping is the rate at which velocity is lost, per second.
inline void
IntegrateParticle(particle *Particle, v3 ddP, f64 Damping, f64 dt)
{
    f64 Keep = Maximum(0.0, 1.0 - Damping * dt);
    v3 NewP = Particle->P + (Particle->P - Particle->OldP) * Keep + ddP * (dt * dt);
    Particle->OldP = Particle->P;
    Particle->P = NewP;
}
