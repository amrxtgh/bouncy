#pragma once
#include "core/utils/types.h"

//
// Input, filled by the platform layer once per frame.
//

enum key
{
    // Key_1 to Key_4 stay in order.
    Key_1, Key_2, Key_3, Key_4,
    Key_Up, Key_Down,
    Key_X, Key_Y, Key_Z,
    Key_R, Key_M, Key_Q, Key_V, Key_H,
    Key_Minus, Key_Equals,
    Key_Space,

    // Used by the particle sandbox.
    Key_Left, Key_Right,
    Key_N, Key_F, Key_B, Key_Tab,
    Key_LeftBracket, Key_RightBracket,
    Key_G, Key_W, Key_D, Key_A,
    Key_K, Key_I, Key_C, Key_P,
    Key_Comma, Key_Period,

    Key_Escape,

    Key_Count,
};

struct button_state
{
    b32 EndedDown;
    u32 HalfTransitionCount;
};

struct app_input
{
    // From -1 to 1 across the view, with y pointing up.
    f64 MouseX;
    f64 MouseY;
    button_state MouseLeft;

    b32 QuitRequested;
    button_state Keys[Key_Count];
};

inline b32
WasPressed(button_state Button)
{
    b32 Result = ((Button.HalfTransitionCount > 1) ||
                  ((Button.HalfTransitionCount == 1) && Button.EndedDown));
    return Result;
}
