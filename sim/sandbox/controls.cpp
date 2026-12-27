#pragma once
#include "core/scenes/sandbox.h"
#include "core/utils/timestep.h"
#include "sim/platform/input.h"
#include "sim/render/camera.h"
#include "sim/sandbox/view.h"

// Turns keys into changes of the sandbox, its view and the camera.

#define BURST_COUNT 20
#define ORBIT_RATE Radians(90.0)

// Called once per rendered frame.
inline void
HandleSandboxInput(sandbox_state *State, sandbox_view *View, app_input *Input)
{
    button_state *Keys = Input->Keys;
    forces *Forces = &State->Forces;

    b32 Restart = WasPressed(Keys[Key_R]);
    if(WasPressed(Keys[Key_C])) {State->Compare = !State->Compare; Restart = true;}
    if(Restart)
    {
        ResetSandbox(State);
        View->Selected = 0;
        ClearTrails(View);
    }

    if(WasPressed(Keys[Key_Space])) {State->Paused = !State->Paused;}
    if(WasPressed(Keys[Key_V])) {View->ShowArrows = !View->ShowArrows;}
    if(WasPressed(Keys[Key_P])) {State->Collisions = !State->Collisions;}

    if(!State->Compare)
    {
        if(WasPressed(Keys[Key_F])) {SpawnBody(State);}
        if(WasPressed(Keys[Key_B]))
        {
            for(u32 Index = 0; Index < BURST_COUNT; ++Index)
            {
                SpawnBody(State);
            }
        }
        if(WasPressed(Keys[Key_I]))
        {
            State->Integrator = (integrator)((State->Integrator + 1) % Integrator_Count);
        }
    }

    if(WasPressed(Keys[Key_G])) {Forces->GravityOn = !Forces->GravityOn;}
    if(WasPressed(Keys[Key_W])) {Forces->WindOn = !Forces->WindOn;}
    if(WasPressed(Keys[Key_D])) {Forces->DragOn = !Forces->DragOn;}
    if(WasPressed(Keys[Key_A])) {Forces->AttractorOn = !Forces->AttractorOn;}
    if(WasPressed(Keys[Key_1])) {Forces->Gravity = Clamp(0.0, Forces->Gravity - 1.0, 30.0);}
    if(WasPressed(Keys[Key_2])) {Forces->Gravity = Clamp(0.0, Forces->Gravity + 1.0, 30.0);}
    if(WasPressed(Keys[Key_Comma])) {State->Restitution = Clamp(0.0, State->Restitution - 0.1, 1.0);}
    if(WasPressed(Keys[Key_Period])) {State->Restitution = Clamp(0.0, State->Restitution + 0.1, 1.0);}

    if(WasPressed(Keys[Key_K])) {KickBodies(State);}
    if(WasPressed(Keys[Key_Tab]) && State->Count)
    {
        View->Selected = (View->Selected + 1) % State->Count;
    }
    if(WasPressed(Keys[Key_LeftBracket])) {ScaleMass(State, View->Selected, 0.5);}
    if(WasPressed(Keys[Key_RightBracket])) {ScaleMass(State, View->Selected, 2.0);}

    // Forces or masses may have changed, and the arrows must show it even while paused.
    UpdateAllAccelerations(State);
}

// Runs whole steps for the time that passed. While paused, N runs exactly one.
inline void
RunSandbox(sandbox_state *State, sandbox_view *View, app_input *Input, f64 *Accumulator, f64 FrameTime)
{
    u32 Steps = 0;
    if(State->Paused)
    {
        *Accumulator = 0.0;
        Steps = WasPressed(Input->Keys[Key_N]) ? 1 : 0;
    }
    else
    {
        Steps = StepsDue(Accumulator, FrameTime, SANDBOX_DT);
    }

    for(u32 Step = 0; Step < Steps; ++Step)
    {
        StepSandbox(State, SANDBOX_DT);
        if(State->Compare)
        {
            RecordTrails(View, State);
        }
    }
}

// The arrow keys, held down, circle the camera around its target.
inline void
UpdateOrbit(orbit *Orbit, app_input *Input, f64 dt)
{
    if(Input->Keys[Key_Left].EndedDown) {Orbit->Yaw -= ORBIT_RATE * dt;}
    if(Input->Keys[Key_Right].EndedDown) {Orbit->Yaw += ORBIT_RATE * dt;}
    if(Input->Keys[Key_Up].EndedDown) {Orbit->Pitch += ORBIT_RATE * dt;}
    if(Input->Keys[Key_Down].EndedDown) {Orbit->Pitch -= ORBIT_RATE * dt;}
    // Stop short of straight up, where the view direction and "up" line up.
    Orbit->Pitch = Clamp(Radians(-10.0), Orbit->Pitch, Radians(85.0));
}
