// Draws the character, and the bones and colliders behind it.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/scenes/character.h"
#include "sim/character/view.h"
#include "sim/render/lines.cpp"
#include "sim/render/skinned.cpp"

internal void
DrawLine(renderer *Renderer, v3 A, v3 B, color Color)
{
    segment Segment = {A, B};
    DrawSegments(Renderer, &Segment, 1, Color);
}

internal void
DrawCapsule(renderer *Renderer, capsule Capsule, color Color)
{
    DrawSphere(Renderer, {Capsule.A, Capsule.Radius}, Color);

    v3 Along = Capsule.B - Capsule.A;
    if(Length(Along) > EPSILON)
    {
        DrawSphere(Renderer, {Capsule.B, Capsule.Radius}, Color);
        v3 Side = AnyPerpendicular(Normalize(Along)) * Capsule.Radius;
        v3 Up = Normalize(Cross(Along, Side)) * Capsule.Radius;
        DrawLine(Renderer, Capsule.A + Side, Capsule.B + Side, Color);
        DrawLine(Renderer, Capsule.A - Side, Capsule.B - Side, Color);
        DrawLine(Renderer, Capsule.A + Up, Capsule.B + Up, Color);
        DrawLine(Renderer, Capsule.A - Up, Capsule.B - Up, Color);
    }
}

// Grey: the skeleton. Blue: colliders. Green: where the animation wants each jiggle bone.
// White: where it is; yellow for the chain in the panel.
internal void
DrawBones(renderer *Renderer, character_state *State, character_view *Shown, mat4 *World)
{
    skeleton *Skeleton = &State->Model->Skeleton;
    jiggle_rig *Rig = &State->Model->Rig;

    for(u32 Index = 0; Index < Skeleton->Count; ++Index)
    {
        // A line to the origin of the model would only be in the way.
        s32 Parent = Skeleton->Bones[Index].Parent;
        if((Parent != NO_BONE) && (Skeleton->Bones[Parent].Parent != NO_BONE))
        {
            DrawLine(Renderer, Origin(World[Parent]), Origin(World[Index]), ColorGrey);
        }
    }

    for(u32 Index = 0; Index < Rig->ColliderCount; ++Index)
    {
        jiggle_collider *Collider = Rig->Colliders + Index;
        if(Collider->Bone != NO_BONE)
        {
            mat4 Bone = State->AnimatedWorld[Collider->Bone];
            DrawCapsule(Renderer, {TransformPoint(Bone, Collider->Shape.A),
                                   TransformPoint(Bone, Collider->Shape.B),
                                   Collider->Shape.Radius}, ColorBlue);
        }
    }

    for(u32 Index = 0; Index < Rig->JointCount; ++Index)
    {
        jiggle_joint *Joint = Rig->Joints + Index;
        mat4 Animated = State->AnimatedWorld[Joint->Bone];
        mat4 Bone = World[Joint->Bone];
        v3 Tip = TransformPoint(Bone, Joint->Tip);
        b32 Chosen = (Joint->Chain == Shown->Chain);

        DrawLine(Renderer, Origin(Animated), TransformPoint(Animated, Joint->Tip), ColorGreen);
        DrawLine(Renderer, Origin(Bone), Tip, Chosen ? ColorYellow : ColorWhite);
        DrawPoint(Renderer, Tip, Chosen ? 7.0f : 4.0f, Chosen ? ColorYellow : ColorWhite);
    }
}

internal void
DrawCharacter(renderer *Renderer, skinned_renderer *Skinned, character_state *State,
              character_view *Shown, orbit *Orbit, viewport View, arena *Arena)
{
    model *Model = State->Model;
    BeginFrame(Renderer, View, true);

    f64 Aspect = (f64)View.Width / (f64)View.Height;
    f64 Distance = EyeDistance(Orbit, View);
    v3 Direction = OrbitDirection(Orbit);
    mat4 ViewProjection = (Perspective(CHARACTER_FOV, Aspect, 0.02 * Distance, 20.0 * Distance) *
                           LookAt(Orbit->Target + Direction * Distance, Orbit->Target, {0.0, 1.0, 0.0}));
    SetTransform(Renderer, ViewProjection);

    segment_array Grid = GroundGrid(Arena, 5, 0.25 * ModelHeight(Model), Model->Min.y);
    DrawSegments(Renderer, Grid.Segments, Grid.Count, ColorGrey);

    // The physics gives an extra rotation for each bone. Put them on top of the animated
    // pose, and only then skin.
    pose *Final = PushArray(Arena, 1, pose);
    mat4 *World = PushArray(Arena, Model->Skeleton.Count, mat4);
    ApplyOffsets(&Model->Skeleton, &State->Animated, State->Jiggle.Offsets, Final);
    WorldTransforms(&Model->Skeleton, Final, State->Placement, World);

    if(Shown->Show != Show_Bones)
    {
        // The light stays over the viewer's shoulder.
        v3 Right = {cos(Orbit->Yaw), 0.0, -sin(Orbit->Yaw)};
        v3 Light = Normalize(Direction * 0.6 + v3{0.0, 0.7, 0.0} - Right * 0.45);
        DrawSkinned(Skinned, Model, World, ViewProjection, Light);
    }
    if(Shown->Show != Show_Mesh)
    {
        UseRenderer(Renderer);
        glDisable(GL_DEPTH_TEST);
        DrawBones(Renderer, State, Shown, World);
    }
}
