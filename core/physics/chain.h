#pragma once
#include "core/utils/types.h"
#include "core/collision/sphere.h"
#include "core/math/math.h"
#include "core/physics/particle.h"

#define MAX_CHAIN_PARTICLES 20

// Particles joined root to tip by distance constraints. Particle 0 follows the anchor.
// The same code runs flat (z = 0) and in 3D.
struct chain
{
    particle Particles[MAX_CHAIN_PARTICLES];
    u32 Count;
    f64 SegmentLength;

    v3 Gravity;
    f64 Damping;
    u32 Iterations;

    b32 HasCollider;
    sphere Collider;
};

// Lays the chain out at rest, hanging straight down from the anchor.
inline void
InitializeChain(chain *Chain, u32 Count, f64 SegmentLength, v3 AnchorP)
{
    Assert((Count >= 2) && (Count <= MAX_CHAIN_PARTICLES));
    Assert(SegmentLength > 0.0);

    *Chain = {};
    Chain->Count = Count;
    Chain->SegmentLength = SegmentLength;
    Chain->Damping = 1.0;
    Chain->Iterations = 30;

    for(u32 Index = 0; Index < Count; ++Index)
    {
        v3 P = AnchorP - v3{0.0, SegmentLength * Index, 0.0};
        Chain->Particles[Index].P = P;
        Chain->Particles[Index].OldP = P;
    }
}

inline void
SatisfyConstraints(chain *Chain)
{
    for(u32 Index = 1; Index < Chain->Count; ++Index)
    {
        particle *Parent = Chain->Particles + Index - 1;
        particle *Child = Chain->Particles + Index;

        v3 Delta = Child->P - Parent->P;
        f64 Distance = Length(Delta);
        if(Distance < EPSILON)
        {
            Child->P = Parent->P - v3{0.0, Chain->SegmentLength, 0.0};
        }
        else
        {
            v3 Correction = Delta * ((Distance - Chain->SegmentLength) / Distance);
            if(Index == 1)
            {
                // The parent is the pinned root, so the child takes all of it.
                Child->P = Child->P - Correction;
            }
            else
            {
                Parent->P = Parent->P + Correction * 0.5;
                Child->P = Child->P - Correction * 0.5;
            }
        }
    }
}

inline void
CollideChain(chain *Chain)
{
    if(Chain->HasCollider)
    {
        for(u32 Index = 1; Index < Chain->Count; ++Index)
        {
            particle *Particle = Chain->Particles + Index;
            Particle->P = PushOutOfSphere(Chain->Collider, Particle->P);
        }
    }
}

inline void
StepChain(chain *Chain, v3 AnchorP, f64 dt)
{
    if(Chain->HasCollider)
    {
        AnchorP = PushOutOfSphere(Chain->Collider, AnchorP);
    }

    particle *Root = Chain->Particles;
    Root->OldP = Root->P;
    Root->P = AnchorP;

    for(u32 Index = 1; Index < Chain->Count; ++Index)
    {
        IntegrateParticle(Chain->Particles + Index, Chain->Gravity, Chain->Damping, dt);
    }

    // Collision runs after the constraints in each pass, so no point ends inside.
    for(u32 Iteration = 0; Iteration < Chain->Iterations; ++Iteration)
    {
        SatisfyConstraints(Chain);
        CollideChain(Chain);
    }
}
