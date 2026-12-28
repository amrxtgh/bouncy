#pragma once
#include "core/utils/types.h"
#include "core/animation/motion.h"
#include "core/animation/skeleton.h"
#include "core/assets/model.h"
#include "core/math/math.h"
#include "core/physics/jiggle.h"
#include "core/physics/spring.h"

// A rigged character with jiggle bones. Input and time come in; nothing here touches the
// screen.

#define CHARACTER_DT (1.0 / 60.0)

struct character_state
{
    model *Model;

    b32 Paused;
    b32 JiggleOn;
    u32 StepCount;
    f64 Time;

    motion Motion;
    motion_mix Mix;

    // The character is held by springs, so it can be pulled around and let go.
    v3 PullP;
    spring Hold[3];

    jiggle_tuning Tuning;

    // Where the animation puts the bones, before any physics.
    pose Animated;
    mat4 AnimatedWorld[MAX_BONES];
    mat4 Placement; // of the whole model

    jiggle_state Jiggle;
};

inline f64
ModelHeight(model *Model)
{
    return Maximum(Model->Max.y - Model->Min.y, EPSILON);
}

inline void
UpdateAnimation(character_state *State)
{
    model *Model = State->Model;
    transform Move = AnimatePose(&Model->Skeleton, &Model->Humanoid, &State->Mix, State->Time,
                                 ModelHeight(Model), &State->Animated);
    ApplyConstraints(&Model->Skeleton, &State->Animated, &Model->Constraints);
    Move.P = Move.P + v3{State->Hold[0].P, State->Hold[1].P, State->Hold[2].P};
    State->Placement = ToMat4(Move);
    WorldTransforms(&Model->Skeleton, &State->Animated, State->Placement, State->AnimatedWorld);
}

inline void
RestartJiggle(character_state *State)
{
    ResetJiggle(&State->Jiggle, &State->Model->Rig, &State->Model->Skeleton,
                State->AnimatedWorld, State->Placement);
}

// Restarts the current motion with everything at rest. Pause and the tuning are kept.
inline void
ResetCharacter(character_state *State)
{
    State->StepCount = 0;
    State->Time = 0.0;
    State->PullP = {0.0, 0.0, 0.0};
    for(u32 Index = 0; Index < Motion_Count; ++Index)
    {
        State->Mix.Amounts[Index] = (Index == (u32)State->Motion) ? 1.0 : 0.0;
    }
    for(u32 Axis = 0; Axis < 3; ++Axis)
    {
        State->Hold[Axis] = {0.0, 0.0, 70.0, 10.0};
    }
    UpdateAnimation(State);
    RestartJiggle(State);
}

inline void
InitializeCharacter(character_state *State, model *Model)
{
    *State = {};
    State->Model = Model;
    State->Motion = Motion_Idle;
    State->JiggleOn = true;
    State->Tuning = DefaultTuning();
    ResetCharacter(State);
}

inline void
ToggleJiggle(character_state *State)
{
    State->JiggleOn = !State->JiggleOn;
    // Start from the pose of this moment, not from where the tips were left.
    RestartJiggle(State);
}

// One fixed step of the simulation.
inline void
StepCharacter(character_state *State, f64 dt)
{
    model *Model = State->Model;

    ++State->StepCount;
    State->Time += dt;
    FadeMotions(&State->Mix, State->Motion, dt);
    StepSpring(&State->Hold[0], State->PullP.x, dt);
    StepSpring(&State->Hold[1], State->PullP.y, dt);
    StepSpring(&State->Hold[2], State->PullP.z, dt);
    UpdateAnimation(State);

    if(State->JiggleOn)
    {
        StepJiggle(&State->Jiggle, &Model->Rig, &State->Tuning, &Model->Skeleton,
                   &State->Animated, State->AnimatedWorld, State->Placement, dt);
    }
}
