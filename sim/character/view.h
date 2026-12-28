#pragma once
#include "core/scenes/character.h"
#include "sim/render/camera.h"
#include "sim/render/viewport.h"

// What is shown and selected. The simulation does not depend on it.

#define CHARACTER_FOV Radians(30.0)

enum show_mode
{
    Show_Mesh,
    Show_Both,  // the bones on top of the mesh
    Show_Bones,

    Show_Count,
};

enum tuning_row
{
    Tune_Stiffness,
    Tune_Damping,
    Tune_MaxAngle,
    Tune_Inherit,

    Tune_Count,
};

struct character_view
{
    show_mode Show;
    tuning_row Row;
    u32 Chain; // the chain in the panel

    // While the mouse button is held: where the pointer and the character were at the start.
    b32 Dragging;
    f64 GrabX;
    f64 GrabY;
    v3 GrabPull;
};

// A camera that sees the whole model.
inline orbit
OrbitAround(character_state *State)
{
    model *Model = State->Model;
    orbit Result = {};
    Result.Yaw = Radians(25.0);
    Result.Pitch = Radians(8.0);
    Result.Distance = 0.5 * ModelHeight(Model) / tan(0.5 * CHARACTER_FOV) * 1.45;
    Result.Target = (Model->Min + Model->Max) * 0.5;

    // Center on the body if it is known, not on whatever it carries to one side.
    s32 Spine = Model->Humanoid.Bones[Human_Spine];
    if(Spine != NO_BONE)
    {
        v3 P = Origin(State->AnimatedWorld[Spine]);
        Result.Target = {P.x, Result.Target.y, P.z};
    }
    return Result;
}

// The field of view is fixed vertically, so step back when the window is narrow.
inline f64
EyeDistance(orbit *Orbit, viewport View)
{
    f64 Aspect = (f64)View.Width / (f64)View.Height;
    return Orbit->Distance / Minimum(1.0, Aspect);
}
