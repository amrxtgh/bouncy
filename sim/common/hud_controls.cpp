#pragma once
#include "sim/platform/input.h"
#include "sim/render/text.cpp"

// The panel keys, the same in every program: H hides it, - and = resize its text.
internal void
HandlePanelKeys(text_renderer *Text, b32 *Hidden, app_input *Input)
{
    if(WasPressed(Input->Keys[Key_H])) {*Hidden = !*Hidden;}
    if(WasPressed(Input->Keys[Key_Minus])) {--Text->ScaleStep;}
    if(WasPressed(Input->Keys[Key_Equals])) {++Text->ScaleStep;}
}
