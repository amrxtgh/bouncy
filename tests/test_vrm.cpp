#include <stdio.h>

#include "core/assets/vrm.h"

global_variable u8 Memory[4 * 1024 * 1024];
global_variable model Model;

// Node 0 is a mesh next to the skeleton, as exporters write it. The bones are listed child
// first, to check that numbers in the file are not taken for bones of the skeleton.
#define NODES \
    "\"scene\":0,\"scenes\":[{\"nodes\":[0,4]}],\"nodes\":[" \
    "{\"name\":\"mesh\"}," \
    "{\"name\":\"end\",\"translation\":[0,-0.2,0]}," \
    "{\"name\":\"middle\",\"children\":[1],\"extensions\":{\"VRMC_node_constraint\":{\"constraint\":" \
        "{\"aim\":{\"source\":3,\"aimAxis\":\"NegativeY\",\"weight\":0.25}}}}}," \
    "{\"name\":\"head\",\"children\":[2]}," \
    "{\"name\":\"hips\",\"children\":[3,5]}," \
    "{\"name\":\"\\u5c3e\"}],"

#define EXTENSIONS \
    "\"extensions\":{\"VRMC_vrm\":{\"humanoid\":{\"humanBones\":{\"head\":{\"node\":3},\"chest\":{\"node\":99}}}}," \
    "\"VRMC_springBone\":{" \
    "\"colliders\":[" \
        "{\"node\":3,\"shape\":{\"sphere\":{\"offset\":[1,2,3],\"radius\":0.5}}}," \
        "{\"node\":77,\"shape\":{\"sphere\":{\"radius\":0.5}}}," \
        "{\"node\":4,\"shape\":{\"capsule\":{\"offset\":[0,0,0],\"radius\":0.1,\"tail\":[0,1,0]}}}]," \
    "\"colliderGroups\":[{\"colliders\":[0]},{\"colliders\":[1,2,50]}]," \
    "\"springs\":[" \
        "{\"name\":\"hair\",\"center\":4,\"colliderGroups\":[1,9],\"joints\":[" \
            "{\"node\":3,\"stiffness\":0.5,\"dragForce\":0.25,\"gravityPower\":2,\"gravityDir\":[0,0,1],\"hitRadius\":0.03}," \
            "{\"node\":1}]}," \
        "{\"name\":\"again\",\"joints\":[{\"node\":3},{\"node\":1}]}," \
        "{\"name\":\"upside down\",\"joints\":[{\"node\":1},{\"node\":3}]}," \
        "{\"name\":\"alone\",\"joints\":[{\"node\":4}]}," \
        "{\"name\":\"defaults\",\"joints\":[{\"node\":2},{\"node\":1}]}]}}"

// The skeleton as Assimp gives it for these nodes: parents first, one extra bone on top.
internal void
MakeSkeleton(void)
{
    Model = {};
    transform None = IdentityTransform();
    transform Down = {{0.0, -0.2, 0.0}, IdentityQuat(), {1.0, 1.0, 1.0}};
    transform Middle = {{0.0, -0.1, 0.0}, AxisAngleQuat({0.0, 0.0, 1.0}, PI / 2.0), {1.0, 1.0, 1.0}};
    skeleton *Skeleton = &Model.Skeleton;
    s32 Top = AddBone(Skeleton, "ROOT", NO_BONE, None);
    AddBone(Skeleton, "mesh", Top, None);
    s32 Hips = AddBone(Skeleton, "hips", Top, None);
    s32 Head = AddBone(Skeleton, "head", Hips, None);
    AddBone(Skeleton, "end", AddBone(Skeleton, "middle", Head, Middle), Down);
    AddBone(Skeleton, "\xE5\xB0\xBE", Hips, None);
}

internal json_value *
Parse(const char *Text, arena *Arena)
{
    *Arena = MakeArena(Memory, sizeof(Memory));
    json_value *Result = ParseJson(Text, Arena);
    Assert(Result);
    return Result;
}

int
main(void)
{
    arena Arena;
    MakeSkeleton();
    json_value *Root = Parse("{" NODES EXTENSIONS "}", &Arena);
    ReadVrm(&Model, Root, &Arena);

    skeleton *Skeleton = &Model.Skeleton;
    s32 Head = FindBone(Skeleton, "head");
    s32 MiddleBone = FindBone(Skeleton, "middle");

    // Human bones: found, out of range, and not mentioned
    Assert(Model.Humanoid.Bones[Human_Head] == Head);
    Assert(Model.Humanoid.Bones[Human_Chest] == NO_BONE);
    Assert(Model.Humanoid.Bones[Human_Spine] == NO_BONE);

    // Constraints
    Assert(Model.Constraints.Count == 1);
    bone_constraint *Aim = Model.Constraints.Items;
    Assert((Aim->Type == Constraint_Aim) && (Aim->Bone == MiddleBone) && (Aim->Source == Head));
    Assert((Aim->Axis.y == -1.0) && (Aim->Weight == 0.25));

    // Of the five springs, one repeats a bone, one runs upward and one has no pair
    jiggle_rig *Rig = &Model.Rig;
    Assert((Rig->ChainCount == 2) && (Rig->JointCount == 2));
    Assert(strcmp(Rig->Chains[0].Name, "hair") == 0);
    Assert(strcmp(Rig->Chains[1].Name, "defaults") == 0);
    Assert(Rig->Chains[0].Center == FindBone(Skeleton, "hips"));
    Assert(Rig->Chains[1].Center == NO_BONE);

    // The numbers become units per second. The skipped bone in between still counts for
    // where the tip is.
    jiggle_joint *Joint = Rig->Joints;
    Assert(Joint->Bone == Head);
    Assert(Length(Joint->Tip - v3{0.2, -0.1, 0.0}) < 1e-9);
    Assert(NearlyEqual(Joint->Stiffness, 30.0));
    Assert(NearlyEqual(Joint->Damping, 15.0));
    Assert(Length(Joint->Gravity - v3{0.0, 0.0, 120.0}) < 1e-9);
    Assert(NearlyEqual(Joint->Radius, 0.03));

    // What a joint leaves out has the value from the specification
    Joint = Rig->Joints + Rig->Chains[1].FirstJoint;
    Assert(NearlyEqual(Joint->Stiffness, 60.0) && NearlyEqual(Joint->Damping, 30.0));
    Assert((Length(Joint->Gravity) == 0.0) && (Joint->Radius == 0.0));

    // Colliders keep their numbers. The one on a missing node is not used.
    Assert(Rig->ColliderCount == 3);
    Assert(Length(Rig->Colliders[0].Shape.A - v3{1.0, 2.0, 3.0}) == 0.0);
    Assert(Length(Rig->Colliders[0].Shape.B - v3{1.0, 2.0, 3.0}) == 0.0);
    Assert(Length(Rig->Colliders[2].Shape.B - v3{0.0, 1.0, 0.0}) == 0.0);
    Assert((Rig->Chains[0].ColliderCount == 1) && (Rig->Chains[0].Colliders[0] == 2));

    // Nodes that do not fit the skeleton leave everything empty
    const char *Bad[] =
    {
        "{\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"name\":\"other\"}]," EXTENSIONS "}",
        "{\"scenes\":[{\"nodes\":[0,0]}],\"nodes\":[{\"children\":[0]}]," EXTENSIONS "}",
        "{" EXTENSIONS "}",
    };
    for(u32 Index = 0; Index < ArrayCount(Bad); ++Index)
    {
        MakeSkeleton();
        Root = Parse(Bad[Index], &Arena);
        ReadVrm(&Model, Root, &Arena);
        Assert((Model.Rig.ChainCount == 0) && (Model.Constraints.Count == 0));
    }

    printf("all vrm tests passed\n");
    return 0;
}
