// Loads build/demo.vrm, so run it from the root of the project. Needs Assimp.
#include <stdio.h>

#include "core/assets/import.h"
#include "core/utils/file.h"
#include "core/scenes/character.h"
#include "sim/character/controls.cpp"

#define DEMO "build/demo.vrm"
#define BROKEN "build/broken.vrm"

global_variable u8 Memory[64 * 1024 * 1024];
global_variable model Model;
global_variable character_state State;
global_variable character_view Shown;

internal void
Press(key Key)
{
    app_input Input = {};
    Input.Keys[Key].EndedDown = true;
    Input.Keys[Key].HalfTransitionCount = 1;
    f64 Accumulator = 0.0;
    HandleCharacterInput(&State, &Shown, &Input);
    RunCharacter(&State, &Input, &Accumulator, 0.0);
}

internal void
Run(u32 Steps)
{
    for(u32 Step = 0; Step < Steps; ++Step)
    {
        StepCharacter(&State, CHARACTER_DT);
    }
}

internal f64
WidestSwing(void)
{
    f64 Result = 0.0;
    for(u32 Index = 0; Index < Model.Rig.JointCount; ++Index)
    {
        Assert(isfinite(State.Jiggle.Angles[Index]) && isfinite(Length(State.Jiggle.Tips[Index].P)));
        Result = Maximum(Result, State.Jiggle.Angles[Index]);
    }
    return Result;
}

int
main(void)
{
    char Error[256];
    arena Arena = MakeArena(Memory, sizeof(Memory));
    if(!ImportModel(&Model, DEMO, &Arena, Error, sizeof(Error)))
    {
        printf("%s: %s\n", DEMO, Error);
        return 1;
    }

    //
    // The import
    //

    Assert((Model.MeshCount == 5) && (Model.MaterialCount >= 5));
    Assert(Model.Rig.ChainCount == 15);
    Assert(Model.Rig.JointCount == 7 + 7 + 2 + 2 + 1 + 10 * 3);
    Assert(Model.Rig.ColliderCount == 5);
    for(u32 Index = 0; Index < Human_Count; ++Index)
    {
        Assert(Model.Humanoid.Bones[Index] != NO_BONE);
    }
    Assert((ModelHeight(&Model) > 0.9) && (ModelHeight(&Model) < 1.4));

    // In the rest pose, skinning leaves every vertex where it was modelled
    pose Rest;
    mat4 World[MAX_BONES];
    mat4 Skin[MAX_MESH_JOINTS];
    RestPose(&Model.Skeleton, &Rest);
    WorldTransforms(&Model.Skeleton, &Rest, Identity4(), World);
    for(u32 MeshIndex = 0; MeshIndex < Model.MeshCount; ++MeshIndex)
    {
        mesh *Mesh = Model.Meshes + MeshIndex;
        SkinMatrices(Mesh, World, Skin);
        for(u32 Index = 0; Index < Mesh->VertexCount; ++Index)
        {
            mesh_vertex *Vertex = Mesh->Vertices + Index;
            f32 *W = Vertex->Weights;
            v3 P = {Vertex->P[0], Vertex->P[1], Vertex->P[2]};
            Assert(NearlyEqual(W[0] + W[1] + W[2] + W[3], 1.0));
            Assert(Length(SkinPoint(Vertex, Skin) - P) < 1e-5);
        }
        for(u32 Index = 0; Index < Mesh->IndexCount; ++Index)
        {
            Assert(Mesh->Indices[Index] < Mesh->VertexCount);
        }
    }

    // Files that cannot be used give a message
    model *Other = PushArray(&Arena, 1, model);
    size_t Used = Arena.Used;
    Assert(!ImportModel(Other, "build/no such file.vrm", &Arena, Error, sizeof(Error)) && Error[0]);
    file_contents File = ReadFile(DEMO, &Arena);
    for(u32 Part = 0; Part < 16; ++Part)
    {
        FILE *Broken = fopen(BROKEN, "wb");
        Assert(Broken);
        fwrite(File.Bytes, 1, File.Size * Part / 16, Broken);
        fclose(Broken);
        Assert(!ImportModel(Other, BROKEN, &Arena, Error, sizeof(Error)) && Error[0]);
    }
    remove(BROKEN);
    arena Small = MakeArena(Memory + Used, 64 * 1024);
    Assert(!ImportModel(Other, DEMO, &Small, Error, sizeof(Error)) && Error[0]);
    Arena.Used = Used;

    //
    // The simulation
    //

    InitializeCharacter(&State, &Model);
    Assert(WidestSwing() == 0.0);

    // Every motion moves the chains, and none gets past the limit
    for(u32 Index = Motion_Idle; Index < Motion_Count; ++Index)
    {
        Press((key)(Key_1 + Index));
        Assert(State.Motion == (motion)Index);
        f64 Widest = 0.0;
        for(u32 Step = 0; Step < 600; ++Step)
        {
            Run(1);
            Widest = Maximum(Widest, WidestSwing());
        }
        Assert((Widest > Radians(5.0)) && (Widest < State.Tuning.MaxAngle + 1e-6));
    }

    // The body does not depend on the physics: only the offsets differ
    mat4 Before = State.AnimatedWorld[Model.Humanoid.Bones[Human_Head]];
    Press(Key_P);
    Assert(!State.JiggleOn);
    mat4 After = State.AnimatedWorld[Model.Humanoid.Bones[Human_Head]];
    Assert(Length(Origin(Before) - Origin(After)) == 0.0);
    Run(60);
    for(u32 Index = 0; Index < Model.Skeleton.Count; ++Index)
    {
        Assert(NearlyEqual(State.Jiggle.Offsets[Index].w, 1.0));
    }
    Press(Key_P);
    Assert(State.JiggleOn && (WidestSwing() == 0.0));

    // Paused: time does nothing, N does one step
    Press(Key_Space);
    u32 Steps = State.StepCount;
    app_input Idle = {};
    f64 Accumulator = 0.0;
    RunCharacter(&State, &Idle, &Accumulator, 1.0);
    Assert(State.StepCount == Steps);
    Press(Key_N);
    Assert(State.StepCount == Steps + 1);
    Press(Key_Space);

    // Tuning: Tab picks a row, the brackets change it, D brings the defaults back
    Press(Key_RightBracket);
    Assert(NearlyEqual(State.Tuning.Stiffness, 1.1));
    Press(Key_Tab);
    Press(Key_LeftBracket);
    Assert(NearlyEqual(State.Tuning.Damping, 0.9));
    Press(Key_Tab);
    Press(Key_Tab);
    Assert(Shown.Row == Tune_Inherit);
    for(u32 Index = 0; Index < 20; ++Index)
    {
        Press(Key_RightBracket);
    }
    Assert(State.Tuning.Inherit == 1.0);
    Press(Key_R);
    Assert(State.Tuning.Inherit == 1.0); // a restart keeps the tuning
    Press(Key_D);
    Assert((State.Tuning.Inherit == 0.0) && (State.Tuning.Stiffness == 1.0));

    // The chain in the panel goes around in both directions
    Press(Key_Comma);
    Assert(Shown.Chain == Model.Rig.ChainCount - 1);
    Press(Key_Period);
    Assert(Shown.Chain == 0);

    // Dragging pulls the character along; letting go brings it back
    viewport View = {0, 0, 1000, 500};
    orbit Orbit = OrbitAround(&State);
    Orbit.Yaw = 0.0;
    app_input Drag = {};
    Drag.MouseLeft.EndedDown = true;
    DragCharacter(&State, &Shown, &Orbit, View, &Drag);
    Drag.MouseX = 0.5;
    DragCharacter(&State, &Shown, &Orbit, View, &Drag);
    Assert((State.PullP.x > 0.1) && (fabs(State.PullP.z) < 1e-9));
    f64 Pull = State.PullP.x;
    Run(120);
    Assert(fabs(State.Hold[0].P - Pull) < 0.01);
    Drag.MouseLeft.EndedDown = false;
    DragCharacter(&State, &Shown, &Orbit, View, &Drag);
    Run(120);
    Assert(fabs(State.Hold[0].P) < 0.01);

    printf("all character tests passed\n");
    return 0;
}
