#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"

// A tree of bones, and poses for it. Parents always come before their children, so one
// loop from first to last can place every bone.

#define MAX_BONES 512
#define MAX_NAME 64
#define NO_BONE (-1)

struct bone
{
    char Name[MAX_NAME];
    s32 Parent;     // NO_BONE at the root
    transform Rest; // relative to the parent
    quat RestWorldR; // the rotation of the bone in the rest pose of the whole model
};

struct skeleton
{
    bone Bones[MAX_BONES];
    u32 Count;
};

// One transform per bone, relative to its parent.
struct pose
{
    transform Local[MAX_BONES];
};

// Copies a name into MAX_NAME bytes, cutting it if it is longer.
inline void
CopyName(char *Dest, const char *Source)
{
    size_t Size = strnlen(Source, MAX_NAME - 1);
    memcpy(Dest, Source, Size);
    Dest[Size] = 0;
}

// Returns the index of the new bone. The skeleton must have room (see MAX_BONES).
inline s32
AddBone(skeleton *Skeleton, const char *Name, s32 Parent, transform Rest)
{
    Assert((Skeleton->Count < MAX_BONES) && (Parent < (s32)Skeleton->Count));
    s32 Result = (s32)Skeleton->Count++;

    bone *Bone = Skeleton->Bones + Result;
    *Bone = {};
    CopyName(Bone->Name, Name);
    Bone->Parent = Parent;
    Bone->Rest = Rest;
    Bone->RestWorldR = (Parent == NO_BONE) ? Rest.R : Skeleton->Bones[Parent].RestWorldR * Rest.R;
    return Result;
}

inline s32
FindBone(skeleton *Skeleton, const char *Name)
{
    s32 Result = NO_BONE;
    for(u32 Index = 0; (Index < Skeleton->Count) && (Result == NO_BONE); ++Index)
    {
        // Names longer than MAX_NAME were cut, so compare only what was kept.
        if(strncmp(Skeleton->Bones[Index].Name, Name, MAX_NAME - 1) == 0)
        {
            Result = (s32)Index;
        }
    }
    return Result;
}

inline void
RestPose(skeleton *Skeleton, pose *Pose)
{
    for(u32 Index = 0; Index < Skeleton->Count; ++Index)
    {
        Pose->Local[Index] = Skeleton->Bones[Index].Rest;
    }
}

// Where a bone's parent is. The root bone hangs from the model itself.
inline mat4
ParentWorld(skeleton *Skeleton, mat4 *World, mat4 Model, u32 Index)
{
    s32 Parent = Skeleton->Bones[Index].Parent;
    return (Parent == NO_BONE) ? Model : World[Parent];
}

// Model places the whole skeleton in the world. World receives one matrix per bone.
inline void
WorldTransforms(skeleton *Skeleton, pose *Pose, mat4 Model, mat4 *World)
{
    for(u32 Index = 0; Index < Skeleton->Count; ++Index)
    {
        World[Index] = ParentWorld(Skeleton, World, Model, Index) * ToMat4(Pose->Local[Index]);
    }
}

// Turns a bone about the axes of the model instead of its own, which differ from file to
// file. Correct as long as the bone's ancestors are near their rest pose.
inline void
TurnBone(skeleton *Skeleton, pose *Pose, s32 Index, quat Turn)
{
    if(Index != NO_BONE)
    {
        s32 Parent = Skeleton->Bones[Index].Parent;
        quat ParentR = (Parent == NO_BONE) ? IdentityQuat() : Skeleton->Bones[Parent].RestWorldR;
        transform *Local = Pose->Local + Index;
        Local->R = Conjugate(ParentR) * Turn * ParentR * Local->R;
    }
}

// Adds the simulated rotations on top of the animated pose. Identity offsets change nothing.
inline void
ApplyOffsets(skeleton *Skeleton, pose *Animated, quat *Offsets, pose *Result)
{
    for(u32 Index = 0; Index < Skeleton->Count; ++Index)
    {
        Result->Local[Index] = Animated->Local[Index];
        Result->Local[Index].R = Normalize(Animated->Local[Index].R * Offsets[Index]);
    }
}
