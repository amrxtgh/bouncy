#pragma once
#include "core/utils/types.h"
#include "core/animation/skeleton.h"
#include "core/collision/capsule.h"
#include "core/math/math.h"
#include "core/physics/particle.h"

// Jiggle bones: hair, tails, skirts and single bouncing bones are all this code.
//
// A joint is a bone that swings. Its tip is a Verlet particle, held at a fixed distance
// from the joint. Three things act on the tip: a pull toward where the animation wants it,
// gravity, and its own inertia. The next joint in a chain starts at this tip.
//
// The animation is never changed. The result is one extra rotation per bone.

#define MAX_JIGGLE_JOINTS 512
#define MAX_JIGGLE_CHAINS 128
#define MAX_JIGGLE_COLLIDERS 128
// Collisions and the length pull against each other, so repeat them a few times.
#define JIGGLE_PASSES 4

//
// What the model file says. It does not change while running.
//

struct jiggle_joint
{
    s32 Bone;
    u32 Chain;
    v3 Tip;        // the rest position of the tip, relative to the bone
    f64 Stiffness; // the pull toward the animated pose, m/s^2
    f64 Damping;   // the rate at which velocity is lost, 1/s
    v3 Gravity;    // m/s^2
    f64 Radius;    // of the tip, for collisions
};

struct jiggle_chain
{
    char Name[MAX_NAME];
    u32 FirstJoint;
    u32 JointCount;
    s32 Center; // the chain does not feel the movement of this bone; NO_BONE for none

    u32 ColliderCount;
    u8 Colliders[MAX_JIGGLE_COLLIDERS];
};

// A capsule attached to a bone.
struct jiggle_collider
{
    s32 Bone;
    capsule Shape;
};

struct jiggle_rig
{
    jiggle_joint Joints[MAX_JIGGLE_JOINTS];
    u32 JointCount;
    jiggle_chain Chains[MAX_JIGGLE_CHAINS];
    u32 ChainCount;
    jiggle_collider Colliders[MAX_JIGGLE_COLLIDERS];
    u32 ColliderCount;
};

//
// Tuning, on top of the numbers in the file
//

struct jiggle_tuning
{
    f64 Stiffness; // multiplies the file's value
    f64 Damping;   // multiplies the file's value
    f64 MaxAngle;  // the furthest a joint may swing from its animated direction
    f64 Inherit;   // how much of the parent's turning the chain follows: 0 lags, 1 turns along
};

inline jiggle_tuning
DefaultTuning(void)
{
    jiggle_tuning Result = {1.0, 1.0, Radians(60.0), 0.0};
    return Result;
}

//
// The simulation
//

// Where a bone was one step ago.
struct frame
{
    v3 P;
    quat R;
};

struct jiggle_state
{
    particle Tips[MAX_JIGGLE_JOINTS];
    // For each chain, the animated bone it hangs from, and its center bone.
    frame Anchors[MAX_JIGGLE_CHAINS];
    frame Centers[MAX_JIGGLE_CHAINS];

    // Results
    quat Offsets[MAX_BONES]; // the extra rotation of each bone, for ApplyOffsets
    f64 Angles[MAX_JIGGLE_JOINTS]; // how far each joint swung
};

// The chain hangs at the first joint but turns with that joint's parent.
inline frame
AnchorFrame(jiggle_rig *Rig, u32 Chain, skeleton *Skeleton, mat4 *Animated, mat4 Model)
{
    u32 Bone = (u32)Rig->Joints[Rig->Chains[Chain].FirstJoint].Bone;
    frame Result = {Origin(Animated[Bone]), RotationOf(ParentWorld(Skeleton, Animated, Model, Bone))};
    return Result;
}

inline frame
CenterFrame(jiggle_rig *Rig, u32 Chain, mat4 *Animated)
{
    frame Result = {{0.0, 0.0, 0.0}, IdentityQuat()};
    s32 Center = Rig->Chains[Chain].Center;
    if(Center != NO_BONE)
    {
        Result = {Origin(Animated[Center]), RotationOf(Animated[Center])};
    }
    return Result;
}

// Puts every tip at rest on the animated pose. Animated holds a world matrix per bone.
inline void
ResetJiggle(jiggle_state *State, jiggle_rig *Rig, skeleton *Skeleton, mat4 *Animated, mat4 Model)
{
    *State = {};
    for(u32 Index = 0; Index < MAX_BONES; ++Index)
    {
        State->Offsets[Index] = IdentityQuat();
    }
    for(u32 Index = 0; Index < Rig->JointCount; ++Index)
    {
        jiggle_joint *Joint = Rig->Joints + Index;
        v3 P = TransformPoint(Animated[Joint->Bone], Joint->Tip);
        State->Tips[Index] = {P, P};
    }
    for(u32 Index = 0; Index < Rig->ChainCount; ++Index)
    {
        State->Anchors[Index] = AnchorFrame(Rig, Index, Skeleton, Animated, Model);
        State->Centers[Index] = CenterFrame(Rig, Index, Animated);
    }
}

// Moves a particle rigidly, without changing the speed it has: From becomes To, turned by Turn.
inline void
CarryParticle(particle *Particle, v3 From, v3 To, quat Turn)
{
    Particle->P = To + Rotate(Turn, Particle->P - From);
    Particle->OldP = To + Rotate(Turn, Particle->OldP - From);
}

// Moves the tips along with the part of the body's movement they should not feel.
inline void
CarryChain(jiggle_state *State, jiggle_rig *Rig, u32 Index, frame Anchor, frame Center, f64 Inherit)
{
    jiggle_chain *Chain = Rig->Chains + Index;
    frame OldAnchor = State->Anchors[Index];
    frame OldCenter = State->Centers[Index];
    State->Anchors[Index] = Anchor;
    State->Centers[Index] = Center;

    // The center bone's movement is taken over completely.
    quat CenterTurn = Center.R * Conjugate(OldCenter.R);
    v3 Pivot = Center.P + Rotate(CenterTurn, OldAnchor.P - OldCenter.P);
    // Of the anchor's turning, a part of what is left.
    quat AnchorTurn = Anchor.R * Conjugate(OldAnchor.R) * Conjugate(CenterTurn);
    quat Turn = Slerp(IdentityQuat(), AnchorTurn, Inherit);

    for(u32 Joint = 0; Joint < Chain->JointCount; ++Joint)
    {
        particle *Tip = State->Tips + Chain->FirstJoint + Joint;
        CarryParticle(Tip, OldCenter.P, Center.P, CenterTurn);
        CarryParticle(Tip, Pivot, Pivot, Turn);
    }
}

// The nearest direction to Direction that is at most MaxAngle away from Axis.
inline v3
ClampToCone(v3 Direction, v3 Axis, f64 MaxAngle)
{
    v3 Result = Direction;
    f64 Along = Inner(Direction, Axis);
    if(Along < cos(MaxAngle))
    {
        v3 Side = Direction - Axis * Along;
        Side = (Length(Side) > EPSILON) ? Normalize(Side) : AnyPerpendicular(Axis);
        Result = Axis * cos(MaxAngle) + Side * sin(MaxAngle);
    }
    return Result;
}

// Bone is where the animation puts the bone, given how its parents have already swung.
// Returns where the bone ends up.
inline mat4
StepJoint(jiggle_state *State, jiggle_rig *Rig, u32 Index, mat4 Bone, capsule *Colliders,
          jiggle_tuning *Tuning, f64 dt)
{
    jiggle_joint *Joint = Rig->Joints + Index;
    jiggle_chain *Chain = Rig->Chains + Joint->Chain;
    particle *Tip = State->Tips + Index;

    v3 Head = Origin(Bone);
    v3 Target = TransformPoint(Bone, Joint->Tip);
    f64 Size = Length(Target - Head);
    v3 Axis = Normalize(Target - Head);

    // A constant pull along the animated direction. The part along the bone is lost to the
    // length constraint; the rest is proportional to the sine of the angle, like a spring.
    v3 ddP = Axis * (Joint->Stiffness * Tuning->Stiffness) + Joint->Gravity;
    IntegrateParticle(Tip, ddP, Joint->Damping * Tuning->Damping, dt);

    v3 Direction = Axis;
    for(u32 Pass = 0; Pass < JIGGLE_PASSES; ++Pass)
    {
        for(u32 Entry = 0; Entry < Chain->ColliderCount; ++Entry)
        {
            capsule Collider = Colliders[Chain->Colliders[Entry]];
            Collider.Radius += Joint->Radius;
            Tip->P = PushOutOfCapsule(Collider, Tip->P);
        }

        // The limit and the length go last, so they always hold.
        Direction = Normalize(Tip->P - Head);
        if(Length(Direction) == 0.0)
        {
            Direction = Axis;
        }
        Direction = ClampToCone(Direction, Axis, Tuning->MaxAngle);
        Tip->P = Head + Direction * Size;
    }

    // Swing is in world space. The offset is the same turn seen from the bone itself.
    quat Swing = RotationBetween(Axis, Direction);
    quat BoneR = RotationOf(Bone);
    State->Offsets[Joint->Bone] = Conjugate(BoneR) * Swing * BoneR;
    State->Angles[Index] = acos(Clamp(-1.0, Inner(Axis, Direction), 1.0));

    return Translation(Head) * ToMat4(ToMat3(Swing)) * Translation(Head * -1.0) * Bone;
}

// One fixed step. Animated holds the world matrix of every bone in Pose, placed by Model.
inline void
StepJiggle(jiggle_state *State, jiggle_rig *Rig, jiggle_tuning *Tuning, skeleton *Skeleton,
           pose *Pose, mat4 *Animated, mat4 Model, f64 dt)
{
    // Colliders follow the animation, not the swinging bones.
    capsule Colliders[MAX_JIGGLE_COLLIDERS];
    for(u32 Index = 0; Index < Rig->ColliderCount; ++Index)
    {
        jiggle_collider *Collider = Rig->Colliders + Index;
        mat4 Bone = Animated[Collider->Bone];
        Colliders[Index] = {TransformPoint(Bone, Collider->Shape.A),
                            TransformPoint(Bone, Collider->Shape.B),
                            Collider->Shape.Radius};
    }

    for(u32 Index = 0; Index < Rig->ChainCount; ++Index)
    {
        CarryChain(State, Rig, Index,
                   AnchorFrame(Rig, Index, Skeleton, Animated, Model),
                   CenterFrame(Rig, Index, Animated),
                   Tuning->Inherit);
    }

    s32 JointOfBone[MAX_BONES];
    for(u32 Index = 0; Index < Skeleton->Count; ++Index)
    {
        JointOfBone[Index] = -1;
    }
    for(u32 Index = 0; Index < Rig->JointCount; ++Index)
    {
        JointOfBone[Rig->Joints[Index].Bone] = (s32)Index;
    }

    // Parents come first, so every joint sees where its parent has swung to, also when one
    // chain hangs from another.
    mat4 World[MAX_BONES];
    for(u32 Index = 0; Index < Skeleton->Count; ++Index)
    {
        World[Index] = ParentWorld(Skeleton, World, Model, Index) * ToMat4(Pose->Local[Index]);
        if(JointOfBone[Index] >= 0)
        {
            World[Index] = StepJoint(State, Rig, (u32)JointOfBone[Index], World[Index], Colliders, Tuning, dt);
        }
    }
}
