#pragma once
#include "core/scenes/game.h"
#include "sim/platform/input.h"

// Turns keys and the mouse into changes of the game_state.

// Called once per rendered frame.
inline void
HandleInput(game_state *State, app_input *Input)
{
    State->PointerX = HALF_WIDTH * Input->MouseX;
    State->PointerY = HALF_HEIGHT * Input->MouseY;

    for(u32 Index = 0; Index < Milestone_Count; ++Index)
    {
        if(WasPressed(Input->Keys[Key_1 + Index]))
        {
            State->Milestone = (milestone)Index;
            ResetMilestone(State);
        }
    }

    if(WasPressed(Input->Keys[Key_Up]))
    {
        ChangeDamping(State, 1.0);
    }
    if(WasPressed(Input->Keys[Key_Down]))
    {
        ChangeDamping(State, -1.0);
    }
    if(WasPressed(Input->Keys[Key_R]))
    {
        ResetMilestone(State);
    }
}
