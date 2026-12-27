#pragma once
#include "core/scenes/lab.h"
#include "sim/platform/input.h"

// Turns keys into changes of the lab_state and of what is shown.

#define LAB_KEY_STEP Radians(10.0)

struct lab_view
{
    b32 ArrowHidden;
};

// Called once per rendered frame.
inline void
UpdateLab(lab_state *Lab, lab_view *View, app_input *Input, f64 dt)
{
    button_state *Keys = Input->Keys;

    if(WasPressed(Keys[Key_X])) {RotateOrientation(Lab, {1.0, 0.0, 0.0}, LAB_KEY_STEP);}
    if(WasPressed(Keys[Key_Y])) {RotateOrientation(Lab, {0.0, 1.0, 0.0}, LAB_KEY_STEP);}
    if(WasPressed(Keys[Key_Z])) {RotateOrientation(Lab, {0.0, 0.0, 1.0}, LAB_KEY_STEP);}
    if(WasPressed(Keys[Key_R])) {ResetOrientation(Lab);}
    if(WasPressed(Keys[Key_M])) {SetRotationMode(Lab, Rotation_Matrix);}
    if(WasPressed(Keys[Key_Q])) {SetRotationMode(Lab, Rotation_Quaternion);}
    if(WasPressed(Keys[Key_Space])) {Lab->Spinning = !Lab->Spinning;}
    if(WasPressed(Keys[Key_V])) {View->ArrowHidden = !View->ArrowHidden;}

    StepLab(Lab, dt);
}
