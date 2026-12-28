#pragma once
#include <stdio.h>
#include "core/utils/types.h"
#include "core/assets/model.h"
#include "core/utils/arena.h"
#include "core/utils/file.h"
#include "core/utils/json.h"

// Reads the VRM 1.0 parts of a glTF file, which Assimp skips: VRMC_springBone (what
// jiggles, and how), VRMC_vrm (which bone is the head, and so on) and
// VRMC_node_constraint (bones that follow other bones).
// https://github.com/vrm-c/vrm-specification/tree/master/specification/VRMC_springBone-1.0

// VRM gives its forces per frame and leaves the frame rate open. The files are made in
// tools running at 60 Hz, so that is what turns them into real units.
#define VRM_FRAME_RATE 60.0

#define MAX_NODES 4096

inline v3
JsonV3(json_value *Value, v3 Default)
{
    v3 Result = {JsonNumber(JsonElement(Value, 0), Default.x),
                 JsonNumber(JsonElement(Value, 1), Default.y),
                 JsonNumber(JsonElement(Value, 2), Default.z)};
    return Result;
}

// Finds the JSON text in a .gltf file, or in the first chunk of a .glb or .vrm file.
// Returns null if the file is something else.
inline json_value *
ReadGltfJson(file_contents File, arena *Arena)
{
    const char *Text = 0;
    if(File.Bytes && (File.Size >= 20) && (memcmp(File.Bytes, "glTF", 4) == 0))
    {
        u32 Size;
        memcpy(&Size, File.Bytes + 12, sizeof(Size));
        if((Size <= File.Size - 20) && ArenaHasRoom(Arena, (size_t)Size + 1))
        {
            char *Copy = PushArray(Arena, (size_t)Size + 1, char);
            memcpy(Copy, File.Bytes + 20, Size);
            Text = Copy;
        }
    }
    else if(File.Bytes)
    {
        Text = (const char *)File.Bytes;
        while((*Text == ' ') || (*Text == '\t') || (*Text == '\n') || (*Text == '\r'))
        {
            ++Text;
        }
        if(*Text != '{')
        {
            Text = 0;
        }
    }
    return Text ? ParseJson(Text, Arena) : 0;
}

//
// The file refers to nodes by number. The skeleton holds the same tree, but in parent-first
// order, so walk both together to pair them up.
//

struct node_map
{
    json_value *Nodes[MAX_NODES];
    u32 NodeCount;
    s32 Bones[MAX_NODES]; // the bone of each node
    u32 NextBone;
    b32 Failed;
};

inline void
MapNode(node_map *Map, skeleton *Skeleton, json_value *Reference)
{
    s32 Node = JsonIndex(Reference, Map->NodeCount);
    // A node that already has a bone would mean a loop.
    if((Node < 0) || (Map->Bones[Node] != NO_BONE) || (Map->NextBone >= Skeleton->Count))
    {
        Map->Failed = true;
        return;
    }

    u32 Bone = Map->NextBone++;
    Map->Bones[Node] = (s32)Bone;
    const char *Name = JsonText(JsonMember(Map->Nodes[Node], "name"), "");
    if(*Name && (strncmp(Name, Skeleton->Bones[Bone].Name, MAX_NAME - 1) != 0))
    {
        Map->Failed = true;
    }

    json_value *Child = JsonFirst(JsonMember(Map->Nodes[Node], "children"));
    for(; Child && !Map->Failed; Child = Child->Next)
    {
        MapNode(Map, Skeleton, Child);
    }
}

// Returns false if the skeleton does not match the file.
inline b32
MapNodesToBones(node_map *Map, skeleton *Skeleton, json_value *Root)
{
    *Map = {};
    json_value *Nodes = JsonMember(Root, "nodes");
    for(json_value *Node = JsonFirst(Nodes); Node && (Map->NodeCount < MAX_NODES); Node = Node->Next)
    {
        Map->Bones[Map->NodeCount] = NO_BONE;
        Map->Nodes[Map->NodeCount++] = Node;
    }

    json_value *Scenes = JsonMember(Root, "scenes");
    s32 SceneIndex = JsonIndex(JsonMember(Root, "scene"), Scenes ? Scenes->Count : 0);
    json_value *Scene = JsonElement(Scenes, (SceneIndex < 0) ? 0 : (u32)SceneIndex);
    json_value *Roots = JsonMember(Scene, "nodes");

    // Assimp puts one extra bone above several roots.
    Map->NextBone = (Roots && (Roots->Count > 1)) ? 1 : 0;
    for(json_value *Node = JsonFirst(Roots); Node && !Map->Failed; Node = Node->Next)
    {
        MapNode(Map, Skeleton, Node);
    }
    return !Map->Failed && (Map->NextBone == Skeleton->Count);
}

inline s32
BoneOf(node_map *Map, json_value *Reference)
{
    s32 Node = JsonIndex(Reference, Map->NodeCount);
    return (Node < 0) ? NO_BONE : Map->Bones[Node];
}

//
// VRMC_vrm
//

inline void
ReadHumanoid(humanoid *Humanoid, node_map *Map, json_value *Root)
{
    const char *Names[Human_Count] = {"spine", "chest", "head", "leftUpperArm", "rightUpperArm"};

    json_value *Vrm = JsonMember(JsonMember(Root, "extensions"), "VRMC_vrm");
    json_value *Bones = JsonMember(JsonMember(Vrm, "humanoid"), "humanBones");
    for(u32 Index = 0; Index < Human_Count; ++Index)
    {
        Humanoid->Bones[Index] = BoneOf(Map, JsonMember(JsonMember(Bones, Names[Index]), "node"));
    }
}

//
// VRMC_node_constraint
//

// "X", "PositiveX" or "NegativeX", and the same for Y and Z.
inline v3
ReadAxis(json_value *Value)
{
    const char *Name = JsonText(Value, "X");
    size_t Size = strlen(Name);
    char Letter = Size ? Name[Size - 1] : 'X';
    f64 Sign = (strncmp(Name, "Negative", 8) == 0) ? -1.0 : 1.0;

    v3 Result = {Sign, 0.0, 0.0};
    if(Letter == 'Y') {Result = {0.0, Sign, 0.0};}
    if(Letter == 'Z') {Result = {0.0, 0.0, Sign};}
    return Result;
}

inline void
ReadConstraints(constraint_list *List, skeleton *Skeleton, node_map *Map)
{
    for(u32 Node = 0; Node < Map->NodeCount; ++Node)
    {
        json_value *Extension = JsonMember(JsonMember(Map->Nodes[Node], "extensions"), "VRMC_node_constraint");
        json_value *Constraint = JsonMember(Extension, "constraint");
        json_value *Rotation = JsonMember(Constraint, "rotation");
        json_value *Roll = JsonMember(Constraint, "roll");
        json_value *Aim = JsonMember(Constraint, "aim");
        json_value *Any = Rotation ? Rotation : (Roll ? Roll : Aim);

        bone_constraint Item = {};
        Item.Type = Rotation ? Constraint_Rotation : (Roll ? Constraint_Roll : Constraint_Aim);
        Item.Bone = Map->Bones[Node];
        Item.Source = BoneOf(Map, JsonMember(Any, "source"));
        Item.Axis = ReadAxis(JsonMember(Any, Roll ? "rollAxis" : "aimAxis"));
        Item.Weight = Clamp(0.0, JsonNumber(JsonMember(Any, "weight"), 1.0), 1.0);
        if((Item.Bone != NO_BONE) && (Item.Source != NO_BONE) && (Item.Bone != Item.Source))
        {
            Assert(List->Count < ArrayCount(List->Items)); // no bone has two nodes
            List->Items[List->Count++] = Item;
        }
    }
    SortConstraints(Skeleton, List);
}

//
// VRMC_springBone
//

// The rest position of Descendant relative to Bone. Returns false if it is not below it.
inline b32
RestOffset(skeleton *Skeleton, s32 Bone, s32 Descendant, v3 *Result)
{
    mat4 M = Identity4();
    s32 At = Descendant;
    while((At != NO_BONE) && (At != Bone))
    {
        M = ToMat4(Skeleton->Bones[At].Rest) * M;
        At = Skeleton->Bones[At].Parent;
    }
    *Result = Origin(M);
    return (At == Bone) && (Bone != Descendant);
}

inline void
ReadColliders(jiggle_rig *Rig, node_map *Map, json_value *Springs)
{
    json_value *Collider = JsonFirst(JsonMember(Springs, "colliders"));
    for(; Collider && (Rig->ColliderCount < MAX_JIGGLE_COLLIDERS); Collider = Collider->Next)
    {
        // An entry that cannot be used still takes its place, because others count past it.
        jiggle_collider *Dest = Rig->Colliders + Rig->ColliderCount++;
        s32 Bone = BoneOf(Map, JsonMember(Collider, "node"));
        json_value *Shape = JsonMember(Collider, "shape");
        json_value *Capsule = JsonMember(Shape, "capsule");
        json_value *Any = Capsule ? Capsule : JsonMember(Shape, "sphere");

        v3 Offset = JsonV3(JsonMember(Any, "offset"), {0.0, 0.0, 0.0});
        // A sphere is a capsule without a length.
        Dest->Shape.A = Offset;
        Dest->Shape.B = Capsule ? JsonV3(JsonMember(Capsule, "tail"), Offset) : Offset;
        Dest->Shape.Radius = JsonNumber(JsonMember(Any, "radius"), 0.0);
        Dest->Bone = Bone;
    }
}

inline void
AddChainColliders(jiggle_rig *Rig, jiggle_chain *Chain, json_value *Spring, json_value *Groups)
{
    json_value *Reference = JsonFirst(JsonMember(Spring, "colliderGroups"));
    for(; Reference; Reference = Reference->Next)
    {
        s32 Group = JsonIndex(Reference, Groups ? Groups->Count : 0);
        json_value *Entry = (Group < 0) ? 0 : JsonFirst(JsonMember(JsonElement(Groups, (u32)Group), "colliders"));
        for(; Entry && (Chain->ColliderCount < MAX_JIGGLE_COLLIDERS); Entry = Entry->Next)
        {
            s32 Collider = JsonIndex(Entry, Rig->ColliderCount);
            if((Collider >= 0) && (Rig->Colliders[Collider].Bone != NO_BONE) &&
               (Rig->Colliders[Collider].Shape.Radius > 0.0))
            {
                Chain->Colliders[Chain->ColliderCount++] = (u8)Collider;
            }
        }
    }
}

inline void
ReadJiggleRig(jiggle_rig *Rig, skeleton *Skeleton, node_map *Map, json_value *Root)
{
    json_value *Springs = JsonMember(JsonMember(Root, "extensions"), "VRMC_springBone");
    json_value *Groups = JsonMember(Springs, "colliderGroups");
    ReadColliders(Rig, Map, Springs);

    // A bone can swing for one chain only.
    b32 Taken[MAX_BONES] = {};

    json_value *Spring = JsonFirst(JsonMember(Springs, "springs"));
    for(; Spring && (Rig->ChainCount < MAX_JIGGLE_CHAINS); Spring = Spring->Next)
    {
        jiggle_chain *Chain = Rig->Chains + Rig->ChainCount;
        *Chain = {};
        CopyName(Chain->Name, JsonText(JsonMember(Spring, "name"), "unnamed"));
        Chain->FirstJoint = Rig->JointCount;
        Chain->Center = BoneOf(Map, JsonMember(Spring, "center"));
        AddChainColliders(Rig, Chain, Spring, Groups);

        // Each entry swings toward the next one, so the last has no movement of its own.
        json_value *Entry = JsonFirst(JsonMember(Spring, "joints"));
        for(; Entry && Entry->Next && (Rig->JointCount < MAX_JIGGLE_JOINTS); Entry = Entry->Next)
        {
            s32 Bone = BoneOf(Map, JsonMember(Entry, "node"));
            s32 Next = BoneOf(Map, JsonMember(Entry->Next, "node"));
            // Some files put an end right on top of its parent. Such a bone points nowhere
            // and cannot swing, so it is left out.
            v3 Tip;
            if((Bone != NO_BONE) && (Next != NO_BONE) && !Taken[Bone] &&
               RestOffset(Skeleton, Bone, Next, &Tip) && (Length(Tip) > EPSILON))
            {
                // The defaults are the ones in the specification's schema.
                f64 Stiffness = JsonNumber(JsonMember(Entry, "stiffness"), 1.0);
                f64 Drag = JsonNumber(JsonMember(Entry, "dragForce"), 0.5);
                f64 Gravity = JsonNumber(JsonMember(Entry, "gravityPower"), 0.0);
                v3 Down = JsonV3(JsonMember(Entry, "gravityDir"), {0.0, -1.0, 0.0});

                jiggle_joint *Joint = Rig->Joints + Rig->JointCount++;
                Joint->Bone = Bone;
                Joint->Chain = Rig->ChainCount;
                Joint->Tip = Tip;
                Joint->Stiffness = Maximum(0.0, Stiffness) * VRM_FRAME_RATE;
                Joint->Damping = Clamp(0.0, Drag, 1.0) * VRM_FRAME_RATE;
                Joint->Gravity = Down * (Gravity * VRM_FRAME_RATE);
                Joint->Radius = Maximum(0.0, JsonNumber(JsonMember(Entry, "hitRadius"), 0.0));
                Taken[Bone] = true;
                ++Chain->JointCount;
            }
        }

        if(Chain->JointCount > 0)
        {
            ++Rig->ChainCount;
        }
    }
}

// Fills the humanoid, the constraints and the jiggle rig. Without VRM data they stay empty.
inline void
ReadVrm(model *Model, json_value *Root, arena *Arena)
{
    if(JsonMember(Root, "extensions") && ArenaHasRoom(Arena, sizeof(node_map)))
    {
        node_map *Map = PushArray(Arena, 1, node_map);
        if(MapNodesToBones(Map, &Model->Skeleton, Root))
        {
            ReadHumanoid(&Model->Humanoid, Map, Root);
            ReadConstraints(&Model->Constraints, &Model->Skeleton, Map);
            ReadJiggleRig(&Model->Rig, &Model->Skeleton, Map, Root);
        }
        else
        {
            fprintf(stderr, "The skeleton does not match the file's nodes, so nothing will jiggle.\n");
        }
    }
}
