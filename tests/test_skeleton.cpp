#include <stdio.h>

#include "core/animation/constraints.h"
#include "core/animation/skeleton.h"
#include "core/assets/model.h"

global_variable skeleton Skeleton;
global_variable pose Pose;
global_variable mat4 World[MAX_BONES];

internal b32
Same(v3 A, v3 B)
{
    return Length(A - B) < 1e-9;
}

internal transform
Placed(v3 P, quat R)
{
    transform Result = {P, R, {1.0, 1.0, 1.0}};
    return Result;
}

internal f64
AngleBetween(quat A, quat B)
{
    return 2.0 * acos(Minimum(1.0, fabs(Inner(Normalize(A), Normalize(B)))));
}

int
main(void)
{
    v3 X = {1.0, 0.0, 0.0};
    v3 Y = {0.0, 1.0, 0.0};
    v3 Z = {0.0, 0.0, 1.0};
    quat None = IdentityQuat();

    // A transform scales, then rotates, then moves
    transform T = {{1.0, 2.0, 3.0}, AxisAngleQuat(Z, PI / 2.0), {2.0, 1.0, 1.0}};
    Assert(Same(TransformPoint(ToMat4(T), X), {1.0, 4.0, 3.0}));
    Assert(AngleBetween(RotationOf(ToMat4(T)), T.R) < 1e-6);

    // The shortest rotation, also between opposite vectors
    v3 A = Normalize(v3{1.0, 2.0, -0.5});
    v3 B = Normalize(v3{-0.3, 0.4, 2.0});
    Assert(Same(Rotate(RotationBetween(A, B), A), B));
    Assert(Same(Rotate(RotationBetween(A, A * -1.0), A), A * -1.0));
    Assert(AngleBetween(RotationBetween(A, A), None) < 1e-6);

    // A three-bone arm along X, whose bones have their own axes
    quat Odd = AxisAngleQuat(X, 1.0);
    s32 Root = AddBone(&Skeleton, "root", NO_BONE, Placed({0.0, 1.0, 0.0}, AxisAngleQuat(Y, 0.7)));
    s32 Upper = AddBone(&Skeleton, "upper", Root, Placed({0.0, 0.0, 0.0}, Conjugate(AxisAngleQuat(Y, 0.7)) * Odd));
    s32 Lower = AddBone(&Skeleton, "lower", Upper, Placed({1.0, 0.0, 0.0}, None));
    s32 Hand = AddBone(&Skeleton, "hand", Lower, Placed({1.0, 0.0, 0.0}, None));
    Assert((FindBone(&Skeleton, "lower") == Lower) && (FindBone(&Skeleton, "nose") == NO_BONE));

    RestPose(&Skeleton, &Pose);
    WorldTransforms(&Skeleton, &Pose, Identity4(), World);
    Assert(Same(Origin(World[Hand]), {2.0, 1.0, 0.0}));
    Assert(AngleBetween(Skeleton.Bones[Hand].RestWorldR, RotationOf(World[Hand])) < 1e-6);

    // TurnBone uses the axes of the model, whatever the bone's own axes are
    TurnBone(&Skeleton, &Pose, Upper, AxisAngleQuat(Z, -PI / 2.0));
    WorldTransforms(&Skeleton, &Pose, Identity4(), World);
    Assert(Same(Origin(World[Hand]), {0.0, -1.0, 0.0}));

    // Offsets go on top of the pose; identity offsets change nothing
    quat Offsets[MAX_BONES];
    for(u32 Index = 0; Index < MAX_BONES; ++Index)
    {
        Offsets[Index] = None;
    }
    pose Final;
    ApplyOffsets(&Skeleton, &Pose, Offsets, &Final);
    Assert(AngleBetween(Final.Local[Upper].R, Pose.Local[Upper].R) < 1e-6);
    Offsets[Upper] = AxisAngleQuat(X, 0.5);
    ApplyOffsets(&Skeleton, &Pose, Offsets, &Final);
    Assert(AngleBetween(Final.Local[Upper].R, Pose.Local[Upper].R * Offsets[Upper]) < 1e-6);

    // Skinning: a vertex shared by two bones ends halfway between where each would take it
    mesh_joint Joints[2] = {{(u32)Upper, Translation({0.0, -1.0, 0.0})}, {(u32)Lower, Translation({-1.0, -1.0, 0.0})}};
    mesh Mesh = {};
    Mesh.Joints = Joints;
    Mesh.JointCount = 2;
    mat4 Skin[2];
    WorldTransforms(&Skeleton, &Pose, Identity4(), World);
    SkinMatrices(&Mesh, World, Skin);
    mesh_vertex Vertex = {{1.5f, 1.0f, 0.0f}, {}, {}, {0, 1, 0, 0}, {0.5f, 0.5f, 0.0f, 0.0f}};
    v3 ByUpper = TransformPoint(Skin[0], {1.5, 1.0, 0.0});
    v3 ByLower = TransformPoint(Skin[1], {1.5, 1.0, 0.0});
    Assert(Same(SkinPoint(&Vertex, Skin), (ByUpper + ByLower) * 0.5));

    //
    // Constraints. The helpers have other rest rotations than the bones they follow.
    //
    Skeleton = {};
    Root = AddBone(&Skeleton, "root", NO_BONE, Placed({0.0, 0.0, 0.0}, None));
    s32 Arm = AddBone(&Skeleton, "arm", Root, Placed({0.0, 0.0, 0.0}, None));
    s32 Elbow = AddBone(&Skeleton, "elbow", Arm, Placed({1.0, 0.0, 0.0}, None));
    s32 Sleeve = AddBone(&Skeleton, "sleeve", Root, Placed({0.0, 0.0, 0.0}, AxisAngleQuat(X, 0.4)));
    s32 Twist = AddBone(&Skeleton, "twist", Root, Placed({0.0, 0.0, 0.0}, None));
    s32 Copy = AddBone(&Skeleton, "copy", Root, Placed({0.0, 0.0, 0.0}, AxisAngleQuat(Y, 1.0)));

    constraint_list List = {};
    // Listed before the one it depends on, so this needs sorting
    List.Items[List.Count++] = {Constraint_Rotation, Copy, Twist, X, 1.0};
    List.Items[List.Count++] = {Constraint_Roll, Twist, Arm, X, 0.5};
    List.Items[List.Count++] = {Constraint_Aim, Sleeve, Elbow, X, 1.0};
    SortConstraints(&Skeleton, &List);
    Assert((List.Items[0].Bone == Twist) && (List.Items[1].Bone == Copy));

    // At rest, constraints do nothing
    RestPose(&Skeleton, &Pose);
    ApplyConstraints(&Skeleton, &Pose, &List);
    for(u32 Index = 0; Index < Skeleton.Count; ++Index)
    {
        Assert(AngleBetween(Pose.Local[Index].R, Skeleton.Bones[Index].Rest.R) < 1e-6);
    }

    // The sleeve points at the elbow, and the twist bone takes half of the turn around X
    quat Roll = AxisAngleQuat(X, 0.8);
    Pose.Local[Arm].R = AxisAngleQuat(Z, -1.1) * Roll;
    ApplyConstraints(&Skeleton, &Pose, &List);
    WorldTransforms(&Skeleton, &Pose, Identity4(), World);
    Assert(Same(Rotate(RotationOf(World[Sleeve]), X), Origin(World[Elbow])));
    Assert(AngleBetween(Pose.Local[Twist].R, AxisAngleQuat(X, 0.4)) < 1e-6);
    // The copy repeats the twist bone's turn about its own axes
    Assert(AngleBetween(Pose.Local[Copy].R, AxisAngleQuat(Y, 1.0) * AxisAngleQuat(X, 0.4)) < 1e-6);

    printf("all skeleton tests passed\n");
    return 0;
}
