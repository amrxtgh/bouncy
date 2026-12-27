#pragma once
#include "core/base.h"
#include "core/math/vec3.h"
#include "core/physics/chain.h"
#include "core/physics/spring.h"

#include <math.h>

// The phase 1 milestones. Input and time come in; nothing here touches the screen.

#define CHAIN_PARTICLES 15
#define SEGMENT_LENGTH 0.2
#define HALF_WIDTH 4.0
#define HALF_HEIGHT 3.0

enum milestone
{
    Milestone_Spring,
    Milestone_Ponytail,
    Milestone_Collision,
    Milestone_Chain3D,

    Milestone_Count,
};

struct button_state
{
    b32 EndedDown;
    u32 HalfTransitionCount;
};

struct game_input
{
    // From -1 to 1 across the window, with y pointing up.
    Real MouseX;
    Real MouseY;

    union
    {
        button_state Buttons[8];
        struct
        {
            button_state Milestones[Milestone_Count];
            button_state MoreDamping;
            button_state LessDamping;
            button_state Reset;
            button_state Quit;
        };
    };
};

struct game_state
{
    milestone Milestone;
    Real Time;

    // Last pointer position, scaled to the playground area.
    Real PointerX;
    Real PointerY;

    spring Spring;
    chain Chain;
    Real ChainDamping;
};

inline b32
WasPressed(button_state Button)
{
    b32 Result = ((Button.HalfTransitionCount > 1) ||
                  ((Button.HalfTransitionCount == 1) && Button.EndedDown));
    return Result;
}

inline Vec3
GetAnchorP(game_state *State)
{
    Vec3 Result = {State->PointerX, State->PointerY, 0.0};

    if(State->Milestone == Milestone_Spring)
    {
        Result.x = 0.0;
    }
    else if(State->Milestone == Milestone_Chain3D)
    {
        // The pointer moves the anchor across; it also sways in depth on its own.
        Result = {0.6 * State->PointerX, 0.6 * State->PointerY, sin(2.0 * State->Time)};
    }

    return Result;
}

// Restarts the current milestone and keeps the damping settings.
inline void
ResetMilestone(game_state *State)
{
    State->Time = 0.0;

    State->Spring.P = State->PointerY;
    State->Spring.dP = 0.0;

    chain *Chain = &State->Chain;
    InitializeChain(Chain, CHAIN_PARTICLES, SEGMENT_LENGTH, GetAnchorP(State));
    Chain->Damping = State->ChainDamping;
    if((State->Milestone == Milestone_Collision) || (State->Milestone == Milestone_Chain3D))
    {
        Chain->Gravity = {0.0, -9.81, 0.0};
        Chain->HasCollider = true;
        Chain->Collider = {Vec3{0.0, -1.0, 0.0}, 1.0};
    }
}

inline void
InitializeGame(game_state *State)
{
    *State = {};
    State->Spring.Stiffness = 80.0;
    State->Spring.Damping = 4.0;
    State->ChainDamping = 1.0;
    ResetMilestone(State);
}

inline Real
GetDamping(game_state *State)
{
    return (State->Milestone == Milestone_Spring) ? State->Spring.Damping : State->ChainDamping;
}

inline void
ChangeDamping(game_state *State, Real Direction)
{
    if(State->Milestone == Milestone_Spring)
    {
        State->Spring.Damping = Clamp(0.0, State->Spring.Damping + Direction, 40.0);
    }
    else
    {
        State->ChainDamping = Clamp(0.0, State->ChainDamping + 0.5 * Direction, 20.0);
        State->Chain.Damping = State->ChainDamping;
    }
}

// Called once per rendered frame.
inline void
HandleInput(game_state *State, game_input *Input)
{
    State->PointerX = HALF_WIDTH * Input->MouseX;
    State->PointerY = HALF_HEIGHT * Input->MouseY;

    for(u32 Index = 0; Index < Milestone_Count; ++Index)
    {
        if(WasPressed(Input->Milestones[Index]))
        {
            State->Milestone = (milestone)Index;
            ResetMilestone(State);
        }
    }

    if(WasPressed(Input->MoreDamping))
    {
        ChangeDamping(State, 1.0);
    }
    if(WasPressed(Input->LessDamping))
    {
        ChangeDamping(State, -1.0);
    }
    if(WasPressed(Input->Reset))
    {
        ResetMilestone(State);
    }
}

// Called once per fixed physics step.
inline void
StepGame(game_state *State, Real dt)
{
    State->Time += dt;

    if(State->Milestone == Milestone_Spring)
    {
        StepSpring(&State->Spring, GetAnchorP(State).y, dt);
    }
    else
    {
        StepChain(&State->Chain, GetAnchorP(State), dt);
    }
}
