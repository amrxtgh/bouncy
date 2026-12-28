#pragma once
#include "core/scenes/character.h"
#include "core/utils/timestep.h"
#include "sim/character/view.h"
#include "sim/common/orbit_controls.cpp"
#include "sim/platform/input.h"

// Turns keys and the mouse into changes of the character, its view and the camera.

#define ZOOM_RATE 1.0

inline void
ChangeTuning(jiggle_tuning *Tuning, tuning_row Row, f64 Direction)
{
    switch(Row)
    {
        case Tune_Stiffness: {Tuning->Stiffness = Clamp(0.0, Tuning->Stiffness + 0.1 * Direction, 5.0);} break;
        case Tune_Damping: {Tuning->Damping = Clamp(0.0, Tuning->Damping + 0.1 * Direction, 5.0);} break;
        case Tune_MaxAngle:
        {
            Tuning->MaxAngle = Clamp(0.0, Tuning->MaxAngle + Radians(5.0) * Direction, Radians(180.0));
        } break;
        case Tune_Inherit: {Tuning->Inherit = Clamp(0.0, Tuning->Inherit + 0.1 * Direction, 1.0);} break;
        case Tune_Count: {} break;
    }
}

// Called once per rendered frame.
inline void
HandleCharacterInput(character_state *State, character_view *Shown, app_input *Input)
{
    button_state *Keys = Input->Keys;

    for(u32 Index = 0; Index < Motion_Count; ++Index)
    {
        if(WasPressed(Keys[Key_1 + Index])) {State->Motion = (motion)Index;}
    }
    if(WasPressed(Keys[Key_R])) {ResetCharacter(State);}
    if(WasPressed(Keys[Key_Space])) {State->Paused = !State->Paused;}
    if(WasPressed(Keys[Key_P])) {ToggleJiggle(State);}
    if(WasPressed(Keys[Key_V])) {Shown->Show = (show_mode)((Shown->Show + 1) % Show_Count);}

    if(WasPressed(Keys[Key_Tab])) {Shown->Row = (tuning_row)((Shown->Row + 1) % Tune_Count);}
    if(WasPressed(Keys[Key_LeftBracket])) {ChangeTuning(&State->Tuning, Shown->Row, -1.0);}
    if(WasPressed(Keys[Key_RightBracket])) {ChangeTuning(&State->Tuning, Shown->Row, 1.0);}
    if(WasPressed(Keys[Key_D])) {State->Tuning = DefaultTuning();}

    u32 Chains = State->Model->Rig.ChainCount;
    if(Chains)
    {
        if(WasPressed(Keys[Key_Comma])) {Shown->Chain = (Shown->Chain + Chains - 1) % Chains;}
        if(WasPressed(Keys[Key_Period])) {Shown->Chain = (Shown->Chain + 1) % Chains;}
    }
}

// The arrow keys orbit; Z and X, held down, move closer and further away.
inline void
UpdateCharacterCamera(orbit *Orbit, app_input *Input, f64 Height, f64 dt)
{
    UpdateOrbit(Orbit, Input, dt);
    if(Input->Keys[Key_Z].EndedDown) {Orbit->Distance *= exp(-ZOOM_RATE * dt);}
    if(Input->Keys[Key_X].EndedDown) {Orbit->Distance *= exp(ZOOM_RATE * dt);}
    Orbit->Distance = Clamp(0.5 * Height, Orbit->Distance, 12.0 * Height);
}

// Holding the mouse button drags the character across the view. Letting go lets the
// springs pull it back.
inline void
DragCharacter(character_state *State, character_view *Shown, orbit *Orbit, viewport View, app_input *Input)
{
    if(!Input->MouseLeft.EndedDown)
    {
        Shown->Dragging = false;
        State->PullP = {0.0, 0.0, 0.0};
        return;
    }

    if(!Shown->Dragging)
    {
        Shown->Dragging = true;
        Shown->GrabX = Input->MouseX;
        Shown->GrabY = Input->MouseY;
        Shown->GrabPull = {State->Hold[0].P, State->Hold[1].P, State->Hold[2].P};
    }

    // Half the size of what the camera sees at the character's distance.
    f64 HalfHeight = EyeDistance(Orbit, View) * tan(0.5 * CHARACTER_FOV);
    f64 HalfWidth = HalfHeight * View.Width / View.Height;
    v3 Right = {cos(Orbit->Yaw), 0.0, -sin(Orbit->Yaw)};
    v3 Up = {0.0, 1.0, 0.0};

    v3 Pull = (Shown->GrabPull +
               Right * (HalfWidth * (Input->MouseX - Shown->GrabX)) +
               Up * (HalfHeight * (Input->MouseY - Shown->GrabY)));
    Pull.y = Maximum(0.0, Pull.y);
    State->PullP = Pull;
}

// Runs whole steps for the time that passed. While paused, N runs exactly one.
inline void
RunCharacter(character_state *State, app_input *Input, f64 *Accumulator, f64 FrameTime)
{
    u32 Steps = 0;
    if(State->Paused)
    {
        *Accumulator = 0.0;
        Steps = WasPressed(Input->Keys[Key_N]) ? 1 : 0;
    }
    else
    {
        Steps = StepsDue(Accumulator, FrameTime, CHARACTER_DT);
    }

    for(u32 Step = 0; Step < Steps; ++Step)
    {
        StepCharacter(State, CHARACTER_DT);
    }
}
