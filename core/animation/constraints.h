#pragma once
#include "core/utils/types.h"
#include "core/animation/skeleton.h"
#include "core/math/math.h"

// Helper bones that follow another bone: sleeves that point along the arm, twist bones
// that take half of the wrist's turn. The model breaks at the shoulders without them.
// The rules are those of VRMC_node_constraint:
// https://github.com/vrm-c/vrm-specification/tree/master/specification/VRMC_node_constraint-1.0

enum constraint_type
{
    Constraint_Rotation, // copy the source's turn
    Constraint_Roll,     // copy only the part of it around Axis
    Constraint_Aim,      // point Axis at the source
};

struct bone_constraint
{
    constraint_type Type;
    s32 Bone;
    s32 Source;
    v3 Axis;
    f64 Weight; // 0 stays at rest, 1 follows completely
};

struct constraint_list
{
    bone_constraint Items[MAX_BONES]; // at most one for each bone
    u32 Count;
};

// The matrix of one bone, relative to the model.
inline mat4
BoneInModel(skeleton *Skeleton, pose *Pose, s32 Bone)
{
    mat4 Result = Identity4();
    for(s32 At = Bone; At != NO_BONE; At = Skeleton->Bones[At].Parent)
    {
        Result = ToMat4(Pose->Local[At]) * Result;
    }
    return Result;
}

inline void
ApplyConstraint(skeleton *Skeleton, pose *Pose, bone_constraint *Constraint)
{
    quat Rest = Skeleton->Bones[Constraint->Bone].Rest.R;
    quat SourceRest = Skeleton->Bones[Constraint->Source].Rest.R;
    quat Source = Pose->Local[Constraint->Source].R;
    quat Target = Rest;

    switch(Constraint->Type)
    {
        case Constraint_Rotation:
        {
            Target = Rest * Conjugate(SourceRest) * Source;
        } break;

        case Constraint_Roll:
        {
            // The source's turn, seen from the bone. Taking away the shortest turn that
            // moves Axis the same way leaves the part around Axis.
            quat Turn = Conjugate(Rest) * Source * Conjugate(SourceRest) * Rest;
            quat Bend = RotationBetween(Constraint->Axis, Rotate(Turn, Constraint->Axis));
            Target = Rest * Conjugate(Bend) * Turn;
        } break;

        case Constraint_Aim:
        {
            s32 Parent = Skeleton->Bones[Constraint->Bone].Parent;
            mat4 ParentM = BoneInModel(Skeleton, Pose, Parent);
            quat ParentR = RotationOf(ParentM);
            v3 P = TransformPoint(ParentM, Pose->Local[Constraint->Bone].P);
            v3 To = Normalize(Origin(BoneInModel(Skeleton, Pose, Constraint->Source)) - P);
            if(Length(To) > 0.0)
            {
                quat Turn = RotationBetween(Rotate(ParentR * Rest, Constraint->Axis), To);
                Target = Conjugate(ParentR) * Turn * ParentR * Rest;
            }
        } break;
    }

    Pose->Local[Constraint->Bone].R = Normalize(Slerp(Rest, Target, Constraint->Weight));
}

inline void
ApplyConstraints(skeleton *Skeleton, pose *Pose, constraint_list *List)
{
    for(u32 Index = 0; Index < List->Count; ++Index)
    {
        ApplyConstraint(Skeleton, Pose, List->Items + Index);
    }
}

// Whether A reads a bone that B moves.
inline b32
DependsOn(skeleton *Skeleton, bone_constraint *A, bone_constraint *B)
{
    b32 Result = (A->Source == B->Bone);
    if(A->Type == Constraint_Aim)
    {
        for(s32 At = A->Source; At != NO_BONE; At = Skeleton->Bones[At].Parent)
        {
            Result = Result || (At == B->Bone);
        }
        for(s32 At = Skeleton->Bones[A->Bone].Parent; At != NO_BONE; At = Skeleton->Bones[At].Parent)
        {
            Result = Result || (At == B->Bone);
        }
    }
    return Result;
}

// Puts each constraint after the ones it depends on. Loops are not allowed in the format;
// if there is one anyway, its members keep their order.
inline void
SortConstraints(skeleton *Skeleton, constraint_list *List)
{
    for(u32 Next = 0; Next < List->Count; ++Next)
    {
        u32 Found = Next;
        for(u32 Candidate = Next; Candidate < List->Count; ++Candidate)
        {
            b32 Ready = true;
            for(u32 Other = Next; Other < List->Count; ++Other)
            {
                if((Other != Candidate) && DependsOn(Skeleton, List->Items + Candidate, List->Items + Other))
                {
                    Ready = false;
                }
            }
            if(Ready)
            {
                Found = Candidate;
                break;
            }
        }
        bone_constraint Moved = List->Items[Found];
        List->Items[Found] = List->Items[Next];
        List->Items[Next] = Moved;
    }
}
