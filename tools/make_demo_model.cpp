// Writes a small rigged character as a VRM 1.0 file: ./make_demo_model build/demo.vrm
//
// It exists so the character program and the tests have something to load without a
// downloaded model. The jiggle bones cover the usual cases: a long chain (ponytail, tail),
// short ones (ears), many side by side (skirt) and a single bone (belly).
//
// Every surface is a tube: rings of points along a line, each ring tied to a few bones.
#include <stdarg.h>
#include <stdio.h>

#include "core/math/math.h"
#include "core/utils/arena.h"

#define MAX_NODES 128
#define MAX_JOINT_WEIGHTS 4
#define RING_SIDES 40

//
// The parts of the file
//

struct node
{
    const char *Name;
    char Numbered[32];
    s32 Parent;
    v3 WorldP; // no node is rotated, so this is all there is to know
};

struct influence
{
    u8 Joints[MAX_JOINT_WEIGHTS];
    f32 Weights[MAX_JOINT_WEIGHTS];
};

struct vertex
{
    f32 P[3];
    f32 N[3];
    f32 UV[2];
    influence Influence;
};

enum paint
{
    Paint_Fur,
    Paint_Light,
    Paint_Dark,
    Paint_Hair,
    Paint_Cloth,

    Paint_Count,
};

// All triangles of one color.
struct part
{
    vertex *Vertices;
    u32 VertexCount;
    u32 *Indices;
    u32 IndexCount;
};

#define MAX_PART_VERTICES 20000
#define MAX_PART_INDICES 100000

struct spring_text
{
    char Text[16 * 1024];
    u32 Length;
    u32 Count;
};

global_variable node Nodes[MAX_NODES];
global_variable u32 NodeCount;
global_variable part Parts[Paint_Count];
global_variable spring_text Springs;

//
// Bones
//

internal s32
AddNode(const char *Name, s32 Parent, v3 Offset)
{
    Assert(NodeCount < MAX_NODES);
    node *Node = Nodes + NodeCount;
    Node->Name = Name;
    Node->Parent = Parent;
    Node->WorldP = (Parent < 0) ? Offset : Nodes[Parent].WorldP + Offset;
    return (s32)NodeCount++;
}

// A row of nodes, each Step further along. The first one sits Start away from the parent.
internal void
AddChain(s32 *Result, u32 Count, const char *Name, s32 Parent, v3 Start, v3 Step, v3 Bend)
{
    for(u32 Index = 0; Index < Count; ++Index)
    {
        Result[Index] = AddNode(Name, (Index == 0) ? Parent : Result[Index - 1],
                                (Index == 0) ? Start : Step + Bend * (Index - 1.0));
        node *Node = Nodes + Result[Index];
        snprintf(Node->Numbered, sizeof(Node->Numbered), "%s_%u", Name, Index);
        Node->Name = Node->Numbered;
    }
}

internal void
Append(char *Text, u32 Size, u32 *Length, const char *Format, ...)
{
    va_list Arguments;
    va_start(Arguments, Format);
    int Written = vsnprintf(Text + *Length, Size - *Length, Format, Arguments);
    va_end(Arguments);
    Assert((Written >= 0) && (*Length + (u32)Written < Size));
    *Length += (u32)Written;
}

internal void
AddSpring(const char *Name, s32 *Chain, u32 Count, f64 Stiffness, f64 Drag, f64 Gravity,
          f64 Radius, const char *Groups)
{
    spring_text *S = &Springs;
    Append(S->Text, sizeof(S->Text), &S->Length, "%s{\"name\":\"%s\",\"colliderGroups\":[%s],\"joints\":[",
           S->Count ? "," : "", Name, Groups);
    for(u32 Index = 0; Index < Count; ++Index)
    {
        Append(S->Text, sizeof(S->Text), &S->Length,
               "%s{\"node\":%d,\"stiffness\":%g,\"dragForce\":%g,\"gravityPower\":%g,"
               "\"gravityDir\":[0,-1,0],\"hitRadius\":%g}",
               Index ? "," : "", Chain[Index], Stiffness, Drag, Gravity, Radius);
    }
    Append(S->Text, sizeof(S->Text), &S->Length, "]}");
    ++S->Count;
}

//
// Surfaces
//

internal influence
OneBone(s32 Bone)
{
    influence Result = {{(u8)Bone, 0, 0, 0}, {1.0f, 0.0f, 0.0f, 0.0f}};
    return Result;
}

// Shares a point between two bones: t = 0 is all A, t = 1 is all B.
internal influence
TwoBones(s32 A, s32 B, f64 t)
{
    t = Clamp(0.0, t, 1.0);
    influence Result = {{(u8)A, (u8)B, 0, 0}, {(f32)(1.0 - t), (f32)t, 0.0f, 0.0f}};
    return Result;
}

// Along a chain, At = 1.5 is halfway between nodes 1 and 2. The blend is even at each node
// and gone halfway along the bone, so bends are round.
internal influence
AlongChain(s32 Parent, s32 *Chain, u32 Count, f64 At)
{
    s32 Segment = (s32)Clamp(0.0, floor(At), Count - 2.0);
    f64 t = At - Segment;
    s32 Bone = Chain[Segment];
    influence Result = OneBone(Bone);
    if(t < 0.5)
    {
        Result = TwoBones((Segment == 0) ? Parent : Chain[Segment - 1], Bone, 0.5 + t);
    }
    else if(Segment + 2 < (s32)Count)
    {
        Result = TwoBones(Bone, Chain[Segment + 1], t - 0.5);
    }
    return Result;
}

internal u32
PushPoint(part *Part, v3 P, f64 U, f64 V, influence Influence)
{
    Assert(Part->VertexCount < MAX_PART_VERTICES);
    vertex *Vertex = Part->Vertices + Part->VertexCount;
    *Vertex = {{(f32)P.x, (f32)P.y, (f32)P.z}, {}, {(f32)U, (f32)V}, Influence};
    return Part->VertexCount++;
}

internal void
PushTriangle(part *Part, u32 A, u32 B, u32 C)
{
    Assert(Part->IndexCount + 3 <= MAX_PART_INDICES);
    Part->Indices[Part->IndexCount++] = A;
    Part->Indices[Part->IndexCount++] = B;
    Part->Indices[Part->IndexCount++] = C;
}

// One ring of a tube: an ellipse around Center with the half axes Side and Front.
struct ring
{
    v3 Center;
    v3 Side;
    v3 Front;
    influence Influence;
};

// Joins the rings. The outside is the side away from the centers when the rings run along
// Cross(Front, Side).
internal void
AddTube(paint Paint, ring *Rings, u32 Count)
{
    part *Part = Parts + Paint;
    u32 First = Part->VertexCount;
    for(u32 Index = 0; Index < Count; ++Index)
    {
        ring Ring = Rings[Index];
        for(u32 Side = 0; Side < RING_SIDES; ++Side)
        {
            f64 Angle = 2.0 * PI * Side / RING_SIDES;
            PushPoint(Part, Ring.Center + Ring.Side * sin(Angle) + Ring.Front * cos(Angle),
                      (f64)Side / RING_SIDES, (f64)Index / (Count - 1), Ring.Influence);
        }
    }
    for(u32 Index = 0; Index + 1 < Count; ++Index)
    {
        for(u32 Side = 0; Side < RING_SIDES; ++Side)
        {
            u32 Next = (Side + 1) % RING_SIDES;
            u32 A = First + Index * RING_SIDES + Side;
            u32 B = First + Index * RING_SIDES + Next;
            PushTriangle(Part, A, A + RING_SIDES, B);
            PushTriangle(Part, B, A + RING_SIDES, B + RING_SIDES);
        }
    }
}

internal void
AddBall(paint Paint, v3 Center, v3 Radius, influence Influence)
{
    ring Rings[29];
    for(u32 Index = 0; Index < ArrayCount(Rings); ++Index)
    {
        // The end rings are not quite points, so that every triangle has an area.
        f64 Angle = PI * Clamp(0.004, Index / (ArrayCount(Rings) - 1.0), 0.996);
        Rings[Index] = {Center + v3{0.0, Radius.y * cos(Angle), 0.0},
                        {Radius.x * sin(Angle), 0.0, 0.0},
                        {0.0, 0.0, Radius.z * sin(Angle)},
                        Influence};
    }
    AddTube(Paint, Rings, ArrayCount(Rings));
}

// A limb or a chain: a tube through the nodes, with a width for each one and round ends.
internal void
AddLimb(paint Paint, s32 Parent, s32 *Chain, u32 Count, const f64 *Widths, f64 Flatness)
{
    ring Rings[64];
    u32 RingCount = 0;
    u32 PerBone = 6;
    u32 Last = (Count - 1) * PerBone;

    for(s32 Step = -2; Step <= (s32)Last + 2; ++Step)
    {
        f64 At = Clamp(0.0, (f64)Step / PerBone, Count - 1.0);
        u32 Segment = (u32)Clamp(0.0, floor(At), Count - 2.0);
        f64 t = At - Segment;

        v3 A = Nodes[Chain[Segment]].WorldP;
        v3 B = Nodes[Chain[Segment + 1]].WorldP;
        v3 Along = Normalize(B - A);
        f64 Width = Widths[Segment] + (Widths[Segment + 1] - Widths[Segment]) * t;
        v3 Center = A + (B - A) * t;

        // The two extra rings at each end close it.
        s32 Past = (Step < 0) ? -Step : ((Step > (s32)Last) ? Step - (s32)Last : 0);
        if(Past)
        {
            f64 Angle = (Past == 1) ? Radians(50.0) : Radians(88.0);
            Center = Center + Along * (Width * sin(Angle) * ((Step < 0) ? -1.0 : 1.0));
            Width *= cos(Angle);
        }

        v3 Hint = (fabs(Along.z) > 0.9) ? v3{0.0, 1.0, 0.0} : v3{0.0, 0.0, 1.0};
        v3 Side = Normalize(Cross(Hint, Along));
        v3 Front = Cross(Along, Side);
        Assert(RingCount < ArrayCount(Rings));
        Rings[RingCount++] = {Center, Side * -Width, Front * (Width * Flatness),
                              AlongChain(Parent, Chain, Count, At)};
    }
    AddTube(Paint, Rings, RingCount);
}

// Points that are in the same place share the normal, so seams do not show.
internal void
ComputeNormals(part *Part)
{
    for(u32 Index = 0; Index < Part->IndexCount; Index += 3)
    {
        vertex *Corners[3];
        v3 P[3];
        for(u32 Corner = 0; Corner < 3; ++Corner)
        {
            Corners[Corner] = Part->Vertices + Part->Indices[Index + Corner];
            f32 *From = Corners[Corner]->P;
            P[Corner] = {From[0], From[1], From[2]};
        }
        v3 N = Cross(P[1] - P[0], P[2] - P[0]);
        for(u32 Corner = 0; Corner < 3; ++Corner)
        {
            Corners[Corner]->N[0] += (f32)N.x;
            Corners[Corner]->N[1] += (f32)N.y;
            Corners[Corner]->N[2] += (f32)N.z;
        }
    }
    for(u32 Index = 0; Index < Part->VertexCount; ++Index)
    {
        f32 *N = Part->Vertices[Index].N;
        f64 Size = sqrt((f64)N[0]*N[0] + (f64)N[1]*N[1] + (f64)N[2]*N[2]);
        Assert(Size > 0.0);
        N[0] = (f32)(N[0] / Size);
        N[1] = (f32)(N[1] / Size);
        N[2] = (f32)(N[2] / Size);
    }
}

//
// The character. Meters; it looks along +Z, and its left is +X.
//

#define SKIRT_STRIPS 10
#define SKIRT_JOINTS 4
#define TAIL_JOINTS 8
#define HAIR_JOINTS 8
#define EAR_JOINTS 3

struct character
{
    s32 Hips, Spine, Chest, Neck, Head;
    s32 Arms[2][3];
    s32 Legs[2][3];
    s32 Belly[2];
    s32 Ears[2][EAR_JOINTS];
    s32 Hair[HAIR_JOINTS];
    s32 Tail[TAIL_JOINTS];
    s32 Skirt[SKIRT_STRIPS][SKIRT_JOINTS];
};

internal void
MakeBones(character *C)
{
    s32 Root = AddNode("root", -1, {0.0, 0.0, 0.0});
    C->Hips = AddNode("hips", Root, {0.0, 0.42, 0.0});
    C->Spine = AddNode("spine", C->Hips, {0.0, 0.08, 0.0});
    C->Chest = AddNode("chest", C->Spine, {0.0, 0.12, 0.0});
    C->Neck = AddNode("neck", C->Chest, {0.0, 0.13, 0.0});
    C->Head = AddNode("head", C->Neck, {0.0, 0.04, 0.0});

    for(u32 Side = 0; Side < 2; ++Side)
    {
        f64 Sign = Side ? -1.0 : 1.0;
        AddChain(C->Arms[Side], 3, Side ? "arm_R" : "arm_L", C->Chest, {Sign * 0.10, 0.085, 0.0},
                 {Sign * 0.12, 0.0, 0.0}, {});
        AddChain(C->Legs[Side], 3, Side ? "leg_R" : "leg_L", C->Hips, {Sign * 0.065, -0.03, 0.0},
                 {0.0, -0.17, 0.0}, {});
        AddChain(C->Ears[Side], EAR_JOINTS, Side ? "ear_R" : "ear_L", C->Head,
                 {Sign * 0.105, 0.27, 0.0}, {Sign * 0.045, 0.085, 0.0}, {Sign * 0.02, -0.02, 0.0});
    }

    AddChain(C->Belly, 2, "belly", C->Spine, {0.0, 0.02, 0.02}, {0.0, -0.01, 0.10}, {});
    AddChain(C->Hair, HAIR_JOINTS, "hair", C->Head, {0.0, 0.25, -0.15},
             {0.0, -0.025, -0.060}, {0.0, -0.007, 0.0083});
    AddChain(C->Tail, TAIL_JOINTS, "tail", C->Hips, {0.0, 0.02, -0.09},
             {0.0, -0.02, -0.075}, {0.0, 0.012, 0.0});

    for(u32 Strip = 0; Strip < SKIRT_STRIPS; ++Strip)
    {
        f64 Angle = 2.0 * PI * Strip / SKIRT_STRIPS;
        v3 Out = {sin(Angle), 0.0, cos(Angle)};
        char Name[16];
        snprintf(Name, sizeof(Name), "skirt%u", Strip);
        AddChain(C->Skirt[Strip], SKIRT_JOINTS, Name, C->Hips, Out * 0.115 + v3{0.0, 0.03, 0.0},
                 Out * 0.032 + v3{0.0, -0.06, 0.0}, {});
    }
}

internal void
MakeBody(character *C)
{
    // The trunk, from bottom to top: height, width and depth. The belly pushes the front out.
    const f64 Profile[][3] =
    {
        {0.335, 0.004, 0.004}, {0.34, 0.06, 0.055}, {0.365, 0.105, 0.095}, {0.41, 0.128, 0.115},
        {0.46, 0.133, 0.122}, {0.51, 0.130, 0.122}, {0.56, 0.120, 0.112}, {0.61, 0.107, 0.097},
        {0.66, 0.095, 0.085}, {0.71, 0.082, 0.074}, {0.75, 0.062, 0.060}, {0.79, 0.050, 0.050},
        {0.84, 0.045, 0.045},
    };
    s32 Trunk[4] = {C->Hips, C->Spine, C->Chest, C->Neck};
    ring Rings[ArrayCount(Profile)];
    for(u32 Index = 0; Index < ArrayCount(Profile); ++Index)
    {
        // From top to bottom, so the outside faces out.
        const f64 *Row = Profile[ArrayCount(Profile) - 1 - Index];
        f64 At = 0.0;
        for(u32 Bone = 0; Bone + 1 < ArrayCount(Trunk); ++Bone)
        {
            f64 Low = Nodes[Trunk[Bone]].WorldP.y;
            f64 High = Nodes[Trunk[Bone + 1]].WorldP.y;
            At += Clamp(0.0, (Row[0] - Low) / (High - Low), 1.0);
        }
        Rings[Index] = {{0.0, Row[0], 0.0}, {Row[1], 0.0, 0.0}, {0.0, 0.0, Row[2]},
                        AlongChain(C->Hips, Trunk, ArrayCount(Trunk), At)};
    }
    AddTube(Paint_Fur, Rings, ArrayCount(Rings));

    // A light patch that moves with the belly bone. Its rim stays with the spine.
    u32 First = Parts[Paint_Light].VertexCount;
    AddBall(Paint_Light, {0.0, 0.525, 0.050}, {0.092, 0.100, 0.098}, OneBone(C->Belly[0]));
    for(u32 Index = First; Index < Parts[Paint_Light].VertexCount; ++Index)
    {
        vertex *Vertex = Parts[Paint_Light].Vertices + Index;
        f64 t = Clamp(0.0, (Vertex->P[2] - 0.07) / 0.05, 1.0);
        Vertex->Influence = TwoBones(C->Spine, C->Belly[0], t * t * (3.0 - 2.0 * t));
    }
}

internal void
MakeHead(character *C)
{
    influence Head = OneBone(C->Head);
    v3 P = Nodes[C->Head].WorldP + v3{0.0, 0.14, 0.0};
    AddBall(Paint_Fur, P, {0.185, 0.165, 0.165}, Head);
    AddBall(Paint_Light, P + v3{0.0, -0.055, 0.115}, {0.075, 0.052, 0.065}, Head); // muzzle
    AddBall(Paint_Dark, P + v3{0.0, -0.030, 0.176}, {0.018, 0.012, 0.012}, Head);  // nose
    for(u32 Side = 0; Side < 2; ++Side)
    {
        f64 Sign = Side ? -1.0 : 1.0;
        AddBall(Paint_Dark, P + v3{Sign * 0.075, 0.025, 0.140}, {0.020, 0.030, 0.014}, Head);
        AddBall(Paint_Light, P + v3{Sign * 0.069, 0.037, 0.152}, {0.006, 0.008, 0.005}, Head);

        const f64 EarWidths[EAR_JOINTS] = {0.055, 0.042, 0.010};
        AddLimb(Paint_Fur, C->Head, C->Ears[Side], EAR_JOINTS, EarWidths, 0.45);
    }
    // A cap of hair, and the ponytail that starts at its back.
    AddBall(Paint_Hair, P + v3{0.0, 0.040, -0.030}, {0.189, 0.150, 0.165}, Head);
    AddBall(Paint_Cloth, Nodes[C->Hair[0]].WorldP + v3{0.0, 0.0, -0.012}, {0.040, 0.040, 0.022}, Head);
    const f64 HairWidths[HAIR_JOINTS] = {0.028, 0.045, 0.054, 0.056, 0.052, 0.043, 0.030, 0.008};
    AddLimb(Paint_Hair, C->Head, C->Hair, HAIR_JOINTS, HairWidths, 0.8);
}

internal void
MakeLimbs(character *C)
{
    const f64 ArmWidths[3] = {0.036, 0.033, 0.036};
    const f64 LegWidths[3] = {0.056, 0.047, 0.042};
    for(u32 Side = 0; Side < 2; ++Side)
    {
        AddLimb(Paint_Fur, C->Chest, C->Arms[Side], 3, ArmWidths, 1.0);
        AddLimb(Paint_Fur, C->Hips, C->Legs[Side], 3, LegWidths, 1.0);

        f64 Sign = Side ? -1.0 : 1.0;
        AddBall(Paint_Light, Nodes[C->Arms[Side][2]].WorldP + v3{Sign * 0.02, 0.0, 0.0},
                {0.045, 0.040, 0.042}, OneBone(C->Arms[Side][2]));
        AddBall(Paint_Light, Nodes[C->Legs[Side][2]].WorldP + v3{0.0, -0.005, 0.025},
                {0.050, 0.044, 0.075}, OneBone(C->Legs[Side][2]));
    }

    const f64 TailWidths[TAIL_JOINTS] = {0.026, 0.034, 0.044, 0.053, 0.059, 0.056, 0.040, 0.010};
    AddLimb(Paint_Fur, C->Hips, C->Tail, TAIL_JOINTS, TailWidths, 1.0);
}

// A cone around the hips. Each point follows the two nearest strips and, along them, the
// two nearest joints.
internal void
MakeSkirt(character *C)
{
    part *Part = Parts + Paint_Cloth;
    u32 Around = 60;
    u32 Down = 15;
    u32 First = Part->VertexCount;
    for(u32 Row = 0; Row <= Down; ++Row)
    {
        f64 At = (SKIRT_JOINTS - 1.0) * Row / Down;
        for(u32 Column = 0; Column < Around; ++Column)
        {
            f64 Angle = 2.0 * PI * Column / Around;
            f64 Strip = (f64)SKIRT_STRIPS * Column / Around;
            u32 A = (u32)Strip;
            u32 B = (A + 1) % SKIRT_STRIPS;
            f32 t = (f32)(Strip - A);

            f64 Radius = 0.128 + 0.034 * At + 0.007 * At * cos(10.0 * Angle);
            f64 Y = Nodes[C->Hips].WorldP.y + 0.055 - 0.066 * At;
            influence Along[2] = {AlongChain(C->Hips, C->Skirt[A], SKIRT_JOINTS, At),
                                  AlongChain(C->Hips, C->Skirt[B], SKIRT_JOINTS, At)};
            influence Mixed = {{Along[0].Joints[0], Along[0].Joints[1], Along[1].Joints[0], Along[1].Joints[1]},
                               {Along[0].Weights[0] * (1.0f - t), Along[0].Weights[1] * (1.0f - t),
                                Along[1].Weights[0] * t, Along[1].Weights[1] * t}};
            PushPoint(Part, {Radius * sin(Angle), Y, Radius * cos(Angle)},
                      (f64)Column / Around, (f64)Row / Down, Mixed);
        }
    }
    for(u32 Row = 0; Row < Down; ++Row)
    {
        for(u32 Column = 0; Column < Around; ++Column)
        {
            u32 Next = (Column + 1) % Around;
            u32 A = First + Row * Around + Column;
            u32 B = First + Row * Around + Next;
            PushTriangle(Part, A, A + Around, B);
            PushTriangle(Part, B, A + Around, B + Around);
        }
    }
}

internal void
MakeSprings(character *C)
{
    // Collider groups: 0 head, 1 body, 2 legs.
    AddSpring("ponytail", C->Hair, HAIR_JOINTS, 0.45, 0.22, 0.20, 0.045, "0,1");
    AddSpring("tail", C->Tail, TAIL_JOINTS, 1.30, 0.22, 0.05, 0.030, "2");
    AddSpring("ear left", C->Ears[0], EAR_JOINTS, 1.10, 0.18, 0.0, 0.0, "");
    AddSpring("ear right", C->Ears[1], EAR_JOINTS, 1.10, 0.18, 0.0, 0.0, "");
    AddSpring("belly", C->Belly, 2, 1.60, 0.10, 0.0, 0.0, "");
    for(u32 Strip = 0; Strip < SKIRT_STRIPS; ++Strip)
    {
        char Name[16];
        snprintf(Name, sizeof(Name), "skirt %u", Strip);
        AddSpring(Name, C->Skirt[Strip], SKIRT_JOINTS, 1.00, 0.35, 0.15, 0.012, "2");
    }
}

//
// The file: a JSON chunk, then a binary chunk with the numbers it points to.
//

struct writer
{
    u8 *Bytes; // the binary chunk
    size_t Length;
    char Views[8 * 1024];
    u32 ViewsLength;
    char Accessors[16 * 1024];
    u32 AccessorsLength;
    u32 Count;
};

// Copies one field out of an array of structs, as glTF accessor number Count.
internal u32
AddAccessor(writer *W, const void *Source, size_t Stride, size_t Size, u32 Count,
            const char *Shape, u32 ComponentType, const char *Extra)
{
    size_t Offset = W->Length;
    for(u32 Index = 0; Index < Count; ++Index)
    {
        memcpy(W->Bytes + W->Length, (const u8 *)Source + Index * Stride, Size);
        W->Length += Size;
    }
    W->Length = (W->Length + 3) & ~(size_t)3;

    const char *Comma = W->Count ? "," : "";
    Append(W->Views, sizeof(W->Views), &W->ViewsLength,
           "%s{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu}", Comma, Offset, Size * Count);
    Append(W->Accessors, sizeof(W->Accessors), &W->AccessorsLength,
           "%s{\"bufferView\":%u,\"componentType\":%u,\"count\":%u,\"type\":\"%s\"%s}",
           Comma, W->Count, ComponentType, Count, Shape, Extra);
    return W->Count++;
}

#define GLTF_BYTE 5121
#define GLTF_U32 5125
#define GLTF_F32 5126

internal b32
WriteModel(const char *Path, character *C, arena *Arena)
{
    writer *W = PushArray(Arena, 1, writer);
    W->Bytes = PushArray(Arena, 16 * 1024 * 1024, u8);

    u32 Size = 256 * 1024;
    char *Json = PushArray(Arena, Size, char);
    u32 Length = 0;
#define Write(...) Append(Json, Size, &Length, __VA_ARGS__)

    Write("{\"asset\":{\"version\":\"2.0\",\"generator\":\"bouncy make_demo_model\"},"
          "\"extensionsUsed\":[\"VRMC_vrm\",\"VRMC_springBone\"],\"scene\":0,");

    // The node after the bones holds the mesh.
    Write("\"scenes\":[{\"nodes\":[0,%u]}],\"nodes\":[", NodeCount);
    for(u32 Index = 0; Index < NodeCount; ++Index)
    {
        node *Node = Nodes + Index;
        v3 P = (Node->Parent < 0) ? Node->WorldP : Node->WorldP - Nodes[Node->Parent].WorldP;
        Write("{\"name\":\"%s\",\"translation\":[%.6f,%.6f,%.6f]", Node->Name, P.x, P.y, P.z);
        const char *Before = ",\"children\":[";
        for(u32 Child = 0; Child < NodeCount; ++Child)
        {
            if(Nodes[Child].Parent == (s32)Index)
            {
                Write("%s%u", Before, Child);
                Before = ",";
            }
        }
        Write("%s},", (Before[1] == 0) ? "]" : "");
    }
    Write("{\"name\":\"body\",\"mesh\":0,\"skin\":0}],");

    Write("\"meshes\":[{\"name\":\"body\",\"primitives\":[");
    for(u32 Index = 0; Index < Paint_Count; ++Index)
    {
        part *Part = Parts + Index;
        vertex *V = Part->Vertices;
        v3 Min = {V->P[0], V->P[1], V->P[2]};
        v3 Max = Min;
        for(u32 At = 0; At < Part->VertexCount; ++At)
        {
            f32 *P = V[At].P;
            Min = {Minimum(Min.x, P[0]), Minimum(Min.y, P[1]), Minimum(Min.z, P[2])};
            Max = {Maximum(Max.x, P[0]), Maximum(Max.y, P[1]), Maximum(Max.z, P[2])};
        }
        char Bounds[256];
        snprintf(Bounds, sizeof(Bounds), ",\"min\":[%.9g,%.9g,%.9g],\"max\":[%.9g,%.9g,%.9g]",
                 Min.x, Min.y, Min.z, Max.x, Max.y, Max.z);

        u32 Count = Part->VertexCount;
        u32 P = AddAccessor(W, V->P, sizeof(vertex), sizeof(V->P), Count, "VEC3", GLTF_F32, Bounds);
        u32 N = AddAccessor(W, V->N, sizeof(vertex), sizeof(V->N), Count, "VEC3", GLTF_F32, "");
        u32 UV = AddAccessor(W, V->UV, sizeof(vertex), sizeof(V->UV), Count, "VEC2", GLTF_F32, "");
        u32 J = AddAccessor(W, V->Influence.Joints, sizeof(vertex), 4, Count, "VEC4", GLTF_BYTE, "");
        u32 T = AddAccessor(W, V->Influence.Weights, sizeof(vertex), 16, Count, "VEC4", GLTF_F32, "");
        u32 I = AddAccessor(W, Part->Indices, sizeof(u32), sizeof(u32), Part->IndexCount, "SCALAR", GLTF_U32, "");
        Write("%s{\"attributes\":{\"POSITION\":%u,\"NORMAL\":%u,\"TEXCOORD_0\":%u,\"JOINTS_0\":%u,"
              "\"WEIGHTS_0\":%u},\"indices\":%u,\"material\":%u}", Index ? "," : "", P, N, UV, J, T, I, Index);
    }
    Write("]}],");

    f32 (*InverseBinds)[16] = (f32 (*)[16])PushArray(Arena, 16 * MAX_NODES, f32);
    for(u32 Index = 0; Index < NodeCount; ++Index)
    {
        ToColumnMajor(Translation(Nodes[Index].WorldP * -1.0), InverseBinds[Index]);
    }
    u32 Binds = AddAccessor(W, InverseBinds, sizeof(InverseBinds[0]), sizeof(InverseBinds[0]),
                            NodeCount, "MAT4", GLTF_F32, "");
    // Joint numbers are the same as node numbers.
    Write("\"skins\":[{\"inverseBindMatrices\":%u,\"joints\":[", Binds);
    for(u32 Index = 0; Index < NodeCount; ++Index)
    {
        Write("%s%u", Index ? "," : "", Index);
    }
    Write("]}],\"materials\":[");

    const char *Names[Paint_Count] = {"fur", "light", "dark", "hair", "cloth"};
    const f64 Colors[Paint_Count][3] = // linear
    {
        {0.80, 0.33, 0.10}, {0.90, 0.78, 0.62}, {0.015, 0.012, 0.015}, {0.13, 0.05, 0.035}, {0.05, 0.28, 0.42},
    };
    for(u32 Index = 0; Index < Paint_Count; ++Index)
    {
        // Only the skirt can be seen from inside.
        Write("%s{\"name\":\"%s\",\"doubleSided\":%s,\"pbrMetallicRoughness\":{\"baseColorFactor\":[%g,%g,%g,1],"
              "\"metallicFactor\":0}}", Index ? "," : "", Names[Index], (Index == Paint_Cloth) ? "true" : "false",
              Colors[Index][0], Colors[Index][1], Colors[Index][2]);
    }
    Write("],\"accessors\":[%s],\"bufferViews\":[%s],\"buffers\":[{\"byteLength\":%zu}],",
          W->Accessors, W->Views, W->Length);

    Write("\"extensions\":{\"VRMC_vrm\":{\"specVersion\":\"1.0\",\"meta\":{\"name\":\"Demo\",\"authors\":[\"bouncy\"],"
          "\"licenseUrl\":\"https://vrm.dev/licenses/1.0/\"},\"humanoid\":{\"humanBones\":{");
    Write("\"hips\":{\"node\":%d},\"spine\":{\"node\":%d},\"chest\":{\"node\":%d},\"neck\":{\"node\":%d},\"head\":{\"node\":%d}",
          C->Hips, C->Spine, C->Chest, C->Neck, C->Head);
    const char *ArmNames[3] = {"UpperArm", "LowerArm", "Hand"};
    const char *LegNames[3] = {"UpperLeg", "LowerLeg", "Foot"};
    for(u32 Side = 0; Side < 2; ++Side)
    {
        for(u32 Index = 0; Index < 3; ++Index)
        {
            Write(",\"%s%s\":{\"node\":%d}", Side ? "right" : "left", ArmNames[Index], C->Arms[Side][Index]);
            Write(",\"%s%s\":{\"node\":%d}", Side ? "right" : "left", LegNames[Index], C->Legs[Side][Index]);
        }
    }
    Write("}}},\"VRMC_springBone\":{\"specVersion\":\"1.0\",\"colliders\":[");
    Write("{\"node\":%d,\"shape\":{\"sphere\":{\"offset\":[0,0.14,0],\"radius\":0.165}}},", C->Head);
    Write("{\"node\":%d,\"shape\":{\"capsule\":{\"offset\":[0,-0.02,0],\"radius\":0.105,\"tail\":[0,0.08,0]}}},", C->Spine);
    Write("{\"node\":%d,\"shape\":{\"capsule\":{\"offset\":[0,-0.02,0],\"radius\":0.09,\"tail\":[0,0.06,0]}}},", C->Chest);
    for(u32 Side = 0; Side < 2; ++Side)
    {
        Write("%s{\"node\":%d,\"shape\":{\"capsule\":{\"offset\":[0,0,0],\"radius\":0.06,\"tail\":[0,-0.17,0]}}}",
              Side ? "," : "", C->Legs[Side][0]);
    }
    Write("],\"colliderGroups\":[{\"name\":\"head\",\"colliders\":[0]},{\"name\":\"body\",\"colliders\":[1,2]},"
          "{\"name\":\"legs\",\"colliders\":[3,4]}],\"springs\":[%s]}}}", Springs.Text);
#undef Write

    // Both chunks must end on a multiple of four; JSON is filled up with spaces.
    while(Length % 4)
    {
        Json[Length++] = ' ';
    }
    u32 BinaryLength = (u32)W->Length;
    u32 Header[5] = {0x46546C67, 2, 12 + 8 + Length + 8 + BinaryLength, Length, 0x4E4F534A};
    u32 BinaryHeader[2] = {BinaryLength, 0x004E4942};

    b32 Result = false;
    FILE *File = fopen(Path, "wb");
    if(File)
    {
        Result = ((fwrite(Header, sizeof(Header), 1, File) == 1) &&
                  (fwrite(Json, Length, 1, File) == 1) &&
                  (fwrite(BinaryHeader, sizeof(BinaryHeader), 1, File) == 1) &&
                  (fwrite(W->Bytes, BinaryLength, 1, File) == 1));
        Result = (fclose(File) == 0) && Result;
    }
    return Result;
}

int
main(int ArgumentCount, char **Arguments)
{
    if(ArgumentCount != 2)
    {
        fprintf(stderr, "usage: %s output.vrm\n", Arguments[0]);
        return 1;
    }

    local_persist u8 Memory[64 * 1024 * 1024];
    arena Arena = MakeArena(Memory, sizeof(Memory));
    for(u32 Index = 0; Index < Paint_Count; ++Index)
    {
        Parts[Index].Vertices = PushArray(&Arena, MAX_PART_VERTICES, vertex);
        Parts[Index].Indices = PushArray(&Arena, MAX_PART_INDICES, u32);
    }

    character Character = {};
    MakeBones(&Character);
    MakeBody(&Character);
    MakeHead(&Character);
    MakeLimbs(&Character);
    MakeSkirt(&Character);
    MakeSprings(&Character);
    for(u32 Index = 0; Index < Paint_Count; ++Index)
    {
        ComputeNormals(Parts + Index);
    }

    if(!WriteModel(Arguments[1], &Character, &Arena))
    {
        fprintf(stderr, "Could not write %s\n", Arguments[1]);
        return 1;
    }
    return 0;
}
