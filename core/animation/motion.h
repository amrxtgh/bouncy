#pragma once
#include "core/utils/types.h"
#include "core/animation/skeleton.h"
#include "core/math/math.h"

// The movements the character makes. They are computed, not loaded: VRM files hold no clips.

enum human_bone
{
    Human_Spine,
    Human_Chest,
    Human_Head,
    Human_LeftUpperArm,
    Human_RightUpperArm,

    Human_Count,
};

// The bones a movement needs. NO_BONE where the model has none; those are skipped.
struct humanoid
{
    s32 Bones[Human_Count];
};

enum motion
{
    Motion_Rest, // the pose in the file, usually arms straight out
    Motion_Idle,
    Motion_Hop,
    Motion_Turn,

    Motion_Count,
};

// How strongly each motion plays, from 0 to 1. They fade, so switching does not kick the
// physics with a sudden jump.
struct motion_mix
{
    f64 Amounts[Motion_Count];
};

#define MOTION_FADE_RATE 6.0

inline void
FadeMotions(motion_mix *Mix, motion Wanted, f64 dt)
{
    for(u32 Index = 0; Index < Motion_Count; ++Index)
    {
        f64 Target = (Index == (u32)Wanted) ? 1.0 : 0.0;
        Mix->Amounts[Index] += (Target - Mix->Amounts[Index]) * (1.0 - exp(-MOTION_FADE_RATE * dt));
    }
}

// Fills Pose, and returns where the motion puts the whole model. Height is the model's.
// The character looks along +Z with its left arm along +X, which VRM 1.0 requires.
inline transform
AnimatePose(skeleton *Skeleton, humanoid *Humanoid, motion_mix *Mix, f64 Time, f64 Height, pose *Pose)
{
    RestPose(Skeleton, Pose);

    v3 X = {1.0, 0.0, 0.0};
    v3 Y = {0.0, 1.0, 0.0};
    v3 Z = {0.0, 0.0, 1.0};

    f64 Alive = 1.0 - Mix->Amounts[Motion_Rest];
    f64 Breath = sin(2.0 * PI * 0.25 * Time);
    f64 HopPhase = PI * 1.6 * Time;
    f64 Hop = Mix->Amounts[Motion_Hop] * fabs(sin(HopPhase));

    TurnBone(Skeleton, Pose, Humanoid->Bones[Human_Spine],
             AxisAngleQuat(Z, Alive * Radians(1.0) * sin(2.0 * PI * 0.13 * Time)));
    TurnBone(Skeleton, Pose, Humanoid->Bones[Human_Chest], AxisAngleQuat(X, Alive * Radians(-1.5) * Breath));
    TurnBone(Skeleton, Pose, Humanoid->Bones[Human_Head],
             AxisAngleQuat(Y, Alive * Radians(8.0) * sin(2.0 * PI * 0.11 * Time)) *
             AxisAngleQuat(X, Alive * Radians(2.0) * sin(2.0 * PI * 0.17 * Time)));

    // Arms down, a little further out while in the air.
    f64 ArmAngle = Alive * Radians(68.0 + 1.5 * Breath) - Radians(22.0) * Hop;
    TurnBone(Skeleton, Pose, Humanoid->Bones[Human_LeftUpperArm], AxisAngleQuat(Z, -ArmAngle));
    TurnBone(Skeleton, Pose, Humanoid->Bones[Human_RightUpperArm], AxisAngleQuat(Z, ArmAngle));

    // Quick turns with a stop at each end: the stop is where hair shows its weight.
    f64 Yaw = Radians(55.0) * tanh(3.0 * sin(2.0 * PI * 0.45 * Time)) / tanh(3.0);

    transform Result = IdentityTransform();
    Result.P.y = 0.10 * Height * Hop;
    Result.R = AxisAngleQuat(Y, Mix->Amounts[Motion_Turn] * Yaw);
    return Result;
}
