#include <stdio.h>

#include "core/collision/capsule.h"
#include "core/physics/jiggle.h"

#define DT (1.0 / 60.0)
#define JOINTS 4

global_variable skeleton Skeleton;
global_variable jiggle_rig Rig;
global_variable jiggle_state State;
global_variable pose Pose;
global_variable mat4 World[MAX_BONES];

// Bones 0 and 1 are the body. The chain is 2 to 5, and 6 is its end.
internal void
MakeRig(f64 BoneLength, f64 Stiffness, f64 Damping, v3 Gravity)
{
    Skeleton = {};
    Rig = {};
    AddBone(&Skeleton, "hips", NO_BONE, {{0.0, 1.0, 0.0}, AxisAngleQuat({0.0, 1.0, 0.0}, 0.3), {1.0, 1.0, 1.0}});
    AddBone(&Skeleton, "head", 0, {{0.0, 0.5, 0.0}, AxisAngleQuat({1.0, 0.0, 1.0}, 0.4), {1.0, 1.0, 1.0}});
    for(u32 Index = 0; Index <= JOINTS; ++Index)
    {
        // Every bone has a rest rotation of its own
        v3 P = (Index == 0) ? v3{0.1, 0.2, -0.1} : v3{0.0, -BoneLength, 0.0};
        AddBone(&Skeleton, "hair", (s32)Index + 1, {P, AxisAngleQuat({1.0, 0.2 * Index, 0.0}, 0.15), {1.0, 1.0, 1.0}});
    }

    jiggle_chain *Chain = Rig.Chains + Rig.ChainCount++;
    Chain->JointCount = JOINTS;
    Chain->Center = NO_BONE;
    for(u32 Index = 0; Index < JOINTS; ++Index)
    {
        Rig.Joints[Rig.JointCount++] = {(s32)Index + 2, 0, {0.0, -BoneLength, 0.0}, Stiffness, Damping, Gravity, 0.0};
    }
    RestPose(&Skeleton, &Pose);
}

internal void
Reset(mat4 Model)
{
    WorldTransforms(&Skeleton, &Pose, Model, World);
    ResetJiggle(&State, &Rig, &Skeleton, World, Model);
}

internal void
Step(jiggle_tuning *Tuning, mat4 Model)
{
    WorldTransforms(&Skeleton, &Pose, Model, World);
    StepJiggle(&State, &Rig, Tuning, &Skeleton, &Pose, World, Model, DT);
}

internal f64
WidestSwing(void)
{
    f64 Result = 0.0;
    for(u32 Index = 0; Index < Rig.JointCount; ++Index)
    {
        Result = Maximum(Result, State.Angles[Index]);
    }
    return Result;
}

// The reference implementation from the VRMC_springBone specification, written out as it
// is there. It shares only the vector math with the real code.
struct reference_joint
{
    v3 CurrentTail;
    v3 PrevTail;
};

internal void
StepReference(reference_joint *Joints, quat *Result, f64 StiffnessForce, f64 DragForce, v3 GravityDir,
              f64 GravityPower, f64 BoneLength, mat4 Model)
{
    mat4 Parent = Model * ToMat4(Pose.Local[0]) * ToMat4(Pose.Local[1]);
    v3 BoneAxis = {0.0, -1.0, 0.0};
    for(u32 Index = 0; Index < JOINTS; ++Index)
    {
        transform Local = Pose.Local[Index + 2];
        quat ParentR = RotationOf(Parent);
        v3 WorldP = TransformPoint(Parent, Local.P);
        reference_joint *J = Joints + Index;

        v3 Inertia = (J->CurrentTail - J->PrevTail) * (1.0 - DragForce);
        v3 Stiffness = Rotate(ParentR * Local.R, BoneAxis) * (DT * StiffnessForce);
        v3 External = GravityDir * (DT * GravityPower);
        v3 NextTail = J->CurrentTail + Inertia + Stiffness + External;
        NextTail = WorldP + Normalize(NextTail - WorldP) * BoneLength;
        J->PrevTail = J->CurrentTail;
        J->CurrentTail = NextTail;

        v3 To = Rotate(Conjugate(ParentR * Local.R), Normalize(NextTail - WorldP));
        Result[Index] = Local.R * RotationBetween(BoneAxis, To);
        Parent = Parent * ToMat4(transform{Local.P, Result[Index], Local.S});
    }
}

int
main(void)
{
    jiggle_tuning Free = {1.0, 1.0, PI, 0.0};
    v3 NoGravity = {0.0, 0.0, 0.0};

    // The capsule pushes out sideways from its middle and round its ends
    capsule Capsule = {{0.0, 0.0, 0.0}, {0.0, 2.0, 0.0}, 0.5};
    Assert(Length(PushOutOfCapsule(Capsule, {0.1, 1.0, 0.0}) - v3{0.5, 1.0, 0.0}) < 1e-9);
    Assert(Length(PushOutOfCapsule(Capsule, {0.0, 2.2, 0.0}) - v3{0.0, 2.5, 0.0}) < 1e-9);
    Assert(Length(PushOutOfCapsule(Capsule, {0.0, -0.6, 0.0}) - v3{0.0, -0.6, 0.0}) < 1e-9);

    // With the file's numbers, no limit and nothing in the way, this is exactly the
    // algorithm the VRM specification describes
    f64 StiffnessForce = 0.7;
    f64 DragForce = 0.35;
    f64 GravityPower = 0.4;
    v3 GravityDir = {0.0, -1.0, 0.0};
    MakeRig(0.12, 60.0 * StiffnessForce, 60.0 * DragForce, GravityDir * (60.0 * GravityPower));
    Reset(Identity4());
    reference_joint Reference[JOINTS];
    for(u32 Index = 0; Index < JOINTS; ++Index)
    {
        Reference[Index] = {State.Tips[Index].P, State.Tips[Index].P};
    }
    f64 Moved = 0.0;
    for(u32 Count = 0; Count < 600; ++Count)
    {
        f64 t = Count * DT;
        Pose.Local[1].R = Skeleton.Bones[1].Rest.R * AxisAngleQuat({0.3, 1.0, 0.2}, sin(5.0 * t));
        mat4 Model = Translation({0.3 * sin(4.0 * t), 0.2 * fabs(sin(7.0 * t)), 0.0}) * ToMat4(YRotation(sin(3.0 * t)));
        Step(&Free, Model);

        quat Expected[JOINTS];
        StepReference(Reference, Expected, StiffnessForce, DragForce, GravityDir, GravityPower, 0.12, Model);
        pose Final;
        ApplyOffsets(&Skeleton, &Pose, State.Offsets, &Final);
        for(u32 Index = 0; Index < JOINTS; ++Index)
        {
            Assert(Length(State.Tips[Index].P - Reference[Index].CurrentTail) < 1e-9);
            Assert(fabs(Inner(Final.Local[Index + 2].R, Expected[Index])) > 1.0 - 1e-9);
        }
        Moved = Maximum(Moved, WidestSwing());
    }
    Assert(Moved > Radians(20.0));

    // The offsets put each bone's tip where the particle is, at the right distance
    pose Final;
    mat4 FinalWorld[MAX_BONES];
    ApplyOffsets(&Skeleton, &Pose, State.Offsets, &Final);
    mat4 Model = Translation({0.5, 0.0, 0.0});
    Step(&Free, Model);
    ApplyOffsets(&Skeleton, &Pose, State.Offsets, &Final);
    WorldTransforms(&Skeleton, &Final, Model, FinalWorld);
    for(u32 Index = 0; Index < JOINTS; ++Index)
    {
        Assert(Length(Origin(FinalWorld[Index + 3]) - State.Tips[Index].P) < 1e-9);
        Assert(NearlyEqual(Length(State.Tips[Index].P - Origin(FinalWorld[Index + 2])), 0.12));
    }

    // Without gravity it comes back to the animated pose and stays there
    MakeRig(0.1, 60.0, 12.0, NoGravity);
    Reset(Identity4());
    for(u32 Count = 0; Count < 600; ++Count)
    {
        Step(&Free, Translation({(Count < 10) ? 0.0 : 0.5, 0.0, 0.0}));
    }
    Assert(WidestSwing() < Radians(0.1));

    // Very short, very stiff bones settle too instead of flickering
    MakeRig(0.004, 60.0 * 5.0, 0.0, NoGravity);
    Reset(Identity4());
    for(u32 Count = 0; Count < 1200; ++Count)
    {
        Step(&Free, Translation({(Count < 10) ? 0.0 : 0.5, 0.0, 0.0}));
    }
    Assert(WidestSwing() < Radians(1.0));

    // The limit holds, however hard the body is thrown around
    MakeRig(0.1, 6.0, 1.0, {0.0, -10.0, 0.0});
    Reset(Identity4());
    jiggle_tuning Limited = {1.0, 1.0, Radians(25.0), 0.0};
    f64 Widest = 0.0;
    for(u32 Count = 0; Count < 600; ++Count)
    {
        Step(&Limited, Translation({3.0 * sin(20.0 * Count * DT), 0.0, 0.0}));
        Widest = Maximum(Widest, WidestSwing());
    }
    Assert((Widest > Radians(24.9)) && (Widest < Radians(25.001)));

    // Inherit: when the parent turns, the chain lags behind, or turns along with it
    for(u32 Pass = 0; Pass < 2; ++Pass)
    {
        MakeRig(0.1, 0.0, 0.0, NoGravity);
        Reset(Identity4());
        jiggle_tuning Tuning = {1.0, 1.0, PI, (f64)Pass};
        // Turn about the point the chain hangs from, so that nothing but the turn acts on it
        v3 Pivot = Origin(World[2]);
        mat4 Turn = Translation(Pivot) * ToMat4(ZRotation(0.5)) * Translation(Pivot * -1.0);
        Step(&Tuning, Turn);
        Assert(Pass ? (WidestSwing() < 1e-6) : (WidestSwing() > 0.4));
    }

    // A chain with a center does not feel that bone move, but still feels the head
    MakeRig(0.1, 60.0, 12.0, NoGravity);
    Rig.Chains[0].Center = 0;
    Reset(Identity4());
    for(u32 Count = 0; Count < 60; ++Count)
    {
        Step(&Free, Translation({0.1 * Count, 0.0, 0.0}) * ToMat4(YRotation(0.1 * Count)));
        Assert(WidestSwing() < 1e-6);
    }
    Pose.Local[1].R = Pose.Local[1].R * AxisAngleQuat({0.0, 0.0, 1.0}, 0.8);
    Step(&Free, Translation({6.0, 0.0, 0.0}) * ToMat4(YRotation(6.0)));
    Assert(WidestSwing() > 0.3);

    // A chain falling onto a ball ends up beside it. The first joints can be too close to
    // the ball to clear it, so look at the tips.
    MakeRig(0.1, 1.0, 6.0, {0.0, -10.0, 0.0});
    Pose.Local[1].R = AxisAngleQuat({1.0, 0.0, 0.0}, 1.3);
    WorldTransforms(&Skeleton, &Pose, Identity4(), World);
    v3 Center = Origin(World[2]) + v3{0.0, -0.3, -0.05};
    v3 Local = Rotate(Conjugate(RotationOf(World[0])), Center - Origin(World[0]));
    Rig.Colliders[Rig.ColliderCount++] = {0, {Local, Local, 0.12}};
    Rig.Chains[0].Colliders[Rig.Chains[0].ColliderCount++] = 0;
    for(u32 Index = 0; Index < JOINTS; ++Index)
    {
        Rig.Joints[Index].Radius = 0.02;
    }
    Reset(Identity4());
    f64 Nearest = 1.0;
    for(u32 Count = 0; Count < 900; ++Count)
    {
        Step(&Free, Identity4());
        if(Count > 300)
        {
            for(u32 Index = 0; Index < JOINTS; ++Index)
            {
                Nearest = Minimum(Nearest, Length(State.Tips[Index].P - Center));
            }
        }
    }
    Assert(Nearest > 0.14 - 0.002); // touching
    Assert(Nearest < 0.15);

    printf("all jiggle tests passed\n");
    return 0;
}
