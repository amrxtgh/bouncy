#pragma once
#include "core/utils/types.h"
#include "core/collision/bodies.h"
#include "core/collision/box.h"
#include "core/math/math.h"
#include "core/physics/integrator.h"
#include "core/utils/random.h"

// The particle sandbox. Input and time come in; nothing here touches the screen.

#define MAX_BODIES 256
#define SANDBOX_DT (1.0 / 60.0)
#define MIN_MASS 0.125
#define MAX_MASS 16.0
#define KICK_IMPULSE 5.0

struct sandbox_state
{
    body Bodies[MAX_BODIES];
    u32 Count;

    integrator Integrator;
    forces Forces;
    f64 Restitution; // 1 keeps all the speed, 0 does not bounce
    box Box;

    b32 Paused;
    b32 Collisions; // body against body

    // Comparison mode: body i uses integrator i, with no box or collisions.
    b32 Compare;
    u32 RandomState;
    u32 StepCount;
};

inline void
UpdateAcceleration(sandbox_state *State, body *Body)
{
    Body->ddP = AccelerationAt(&State->Forces, Body->P, Body->dP, Body->Mass);
}

inline void
UpdateAllAccelerations(sandbox_state *State)
{
    for(u32 Index = 0; Index < State->Count; ++Index)
    {
        UpdateAcceleration(State, State->Bodies + Index);
    }
}

inline void
SpawnBody(sandbox_state *State)
{
    if(State->Count < MAX_BODIES)
    {
        body *Body = State->Bodies + State->Count++;
        *Body = {};
        const f64 Masses[4] = {0.5, 1.0, 2.0, 4.0};
        u32 Pick = (u32)RandomBetween(&State->RandomState, 0.0, 3.999);
        SetMass(Body, Masses[Pick]);
        Body->P = {RandomBetween(&State->RandomState, -2.0, 2.0),
                   RandomBetween(&State->RandomState, 2.0, 4.0),
                   RandomBetween(&State->RandomState, -2.0, 2.0)};
        Body->dP = {RandomBetween(&State->RandomState, -2.0, 2.0),
                    RandomBetween(&State->RandomState, 0.0, 2.0),
                    RandomBetween(&State->RandomState, -2.0, 2.0)};
        UpdateAcceleration(State, Body);
    }
}

// Restarts the current mode with its default settings. Pause is kept.
inline void
ResetSandbox(sandbox_state *State)
{
    b32 Paused = State->Paused;
    b32 Compare = State->Compare;
    integrator Integrator = State->Integrator;

    *State = {};
    State->Paused = Paused;
    State->Compare = Compare;
    State->Integrator = Integrator;
    State->RandomState = 2463534242u;
    State->Box = {{-3.0, 0.0, -3.0}, {3.0, 5.0, 3.0}};
    State->Restitution = 0.8;
    State->Collisions = true;

    forces *Forces = &State->Forces;
    Forces->Gravity = 9.81;
    Forces->Wind = {3.0, 0.0, 0.0};
    Forces->Drag = 0.5;
    Forces->Attractor = {0.0, 2.0, 0.0};
    Forces->Stiffness = 4.0;

    if(Compare)
    {
        // Only the spring force: this is where the methods differ visibly.
        Forces->AttractorOn = true;
        State->Count = Integrator_Count;
        for(u32 Index = 0; Index < State->Count; ++Index)
        {
            body *Body = State->Bodies + Index;
            SetMass(Body, 1.0);
            Body->P = Forces->Attractor + v3{2.0, 0.0, 0.0};
            Body->dP = {0.0, 2.0, 2.0};
            UpdateAcceleration(State, Body);
        }
    }
    else
    {
        Forces->GravityOn = true;
        for(u32 Index = 0; Index < 12; ++Index)
        {
            SpawnBody(State);
        }
    }
}

inline void
InitializeSandbox(sandbox_state *State)
{
    *State = {};
    State->Integrator = Integrator_SemiImplicit;
    ResetSandbox(State);
}

// One fixed step of the simulation.
inline void
StepSandbox(sandbox_state *State, f64 dt)
{
    for(u32 Index = 0; Index < State->Count; ++Index)
    {
        integrator Method = State->Compare ? (integrator)Index : State->Integrator;
        IntegrateBody(Method, State->Bodies + Index, &State->Forces, dt);
    }

    if(!State->Compare)
    {
        // Gravity adds up to g*dt of speed per step, so slower impacts are resting contact.
        f64 RestSpeed = State->Forces.GravityOn ? 3.0 * State->Forces.Gravity * dt : 0.0;

        if(State->Collisions)
        {
            for(u32 I = 0; I < State->Count; ++I)
            {
                for(u32 J = I + 1; J < State->Count; ++J)
                {
                    CollideBodies(State->Bodies + I, State->Bodies + J, State->Restitution, RestSpeed);
                }
            }
        }

        // The box goes last, so no body ends the step outside it.
        for(u32 Index = 0; Index < State->Count; ++Index)
        {
            BounceInBox(State->Box, State->Bodies + Index, State->Restitution, RestSpeed);
        }
        UpdateAllAccelerations(State);
    }

    ++State->StepCount;
}

// A sudden change of momentum. Heavy bodies gain less speed from it.
inline void
KickBodies(sandbox_state *State)
{
    v3 Impulse = {};
    for(u32 Index = 0; Index < State->Count; ++Index)
    {
        // In comparison mode every body must get the same kick.
        if((Index == 0) || !State->Compare)
        {
            Impulse = {RandomBetween(&State->RandomState, -0.5, 0.5) * KICK_IMPULSE,
                       KICK_IMPULSE,
                       RandomBetween(&State->RandomState, -0.5, 0.5) * KICK_IMPULSE};
        }
        body *Body = State->Bodies + Index;
        Body->dP = Body->dP + Impulse * (1.0 / Body->Mass);
    }
}

// Scales one body's mass. In comparison mode all bodies stay equal.
inline void
ScaleMass(sandbox_state *State, u32 Chosen, f64 Factor)
{
    for(u32 Index = 0; Index < State->Count; ++Index)
    {
        if(State->Compare || (Index == Chosen))
        {
            body *Body = State->Bodies + Index;
            SetMass(Body, Clamp(MIN_MASS, Body->Mass * Factor, MAX_MASS));
        }
    }
}
