#pragma once
#include "core/base.h"
#include "core/math/vec3.h"

// A Verlet particle: velocity is implied by the current and previous positions.
struct particle
{
    Vec3 P;
    Vec3 OldP;
};

// Damping is the rate at which velocity is lost, per second.
inline void
IntegrateParticle(particle *Particle, Vec3 ddP, Real Damping, Real dt)
{
    Real Keep = Maximum(0.0, 1.0 - Damping * dt);
    Vec3 NewP = Particle->P + (Particle->P - Particle->OldP) * Keep + ddP * (dt * dt);
    Particle->OldP = Particle->P;
    Particle->P = NewP;
}
