// The character panel.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/scenes/character.h"
#include "sim/character/view.h"
#include "sim/render/text.cpp"

internal void
TuningLine(text_renderer *Text, b32 Chosen, const char *Name, const char *Format, f64 Value)
{
    char Number[32];
    SDL_snprintf(Number, sizeof(Number), Format, Value);
    TextLine(Text, "%c %-10s %s", Chosen ? '>' : ' ', Name, Number);
}

internal void
DrawChainMath(text_renderer *Text, character_state *State, u32 Index)
{
    jiggle_rig *Rig = &State->Model->Rig;
    jiggle_chain *Chain = Rig->Chains + Index;
    u32 Last = Chain->FirstJoint + Chain->JointCount - 1;
    jiggle_joint *Joint = Rig->Joints + Last;
    particle Tip = State->Jiggle.Tips[Last];

    f64 Damping = Joint->Damping * State->Tuning.Damping;
    f64 Widest = 0.0;
    for(u32 Entry = 0; Entry < Chain->JointCount; ++Entry)
    {
        Widest = Maximum(Widest, State->Jiggle.Angles[Chain->FirstJoint + Entry]);
    }

    TextHeading(Text, "chain %u of %u  %.22s", Index + 1, Rig->ChainCount, Chain->Name);
    TextLine(Text, "joints %u  colliders %u  center %s", Chain->JointCount, Chain->ColliderCount,
             (Chain->Center == NO_BONE) ? "no" : "yes");
    TextLine(Text, "a = pull + g        (the last joint)");
    TextLine(Text, "pull = %.1f  g = (%.1f %.1f %.1f)", Joint->Stiffness * State->Tuning.Stiffness,
             Joint->Gravity.x, Joint->Gravity.y, Joint->Gravity.z);
    TextLine(Text, "keep = 1 - damping*dt = %.3f", Maximum(0.0, 1.0 - Damping * CHARACTER_DT));
    TextLine(Text, "p' = p + (p - old)*keep + a dt^2");
    TextLine(Text, "tip speed   = %6.3f m/s", Length(Tip.P - Tip.OldP) / CHARACTER_DT);
    TextLine(Text, "widest swing = %5.1f of %.0f deg", Widest * 180.0 / PI, State->Tuning.MaxAngle * 180.0 / PI);
}

internal void
DrawCharacterMath(text_renderer *Text, character_state *State, character_view *Shown,
                  const char *Name, viewport Window)
{
    BeginText(Text, Window, 29);
    model *Model = State->Model;
    jiggle_rig *Rig = &Model->Rig;
    jiggle_tuning *Tuning = &State->Tuning;
    const char *Motions[Motion_Count] = {"rest", "idle", "hop", "turn"};

    TextHeading(Text, "%s  step %u", State->Paused ? "PAUSED" : "running", State->StepCount);
    TextLine(Text, "%.38s", Name);
    TextLine(Text, "motion %s  jiggle %s", Motions[State->Motion], State->JiggleOn ? "on" : "off");
    TextLine(Text, "bones %u  chains %u  joints %u", Model->Skeleton.Count, Rig->ChainCount, Rig->JointCount);

    if(Rig->ChainCount == 0)
    {
        TextLine(Text, "no VRM 1.0 spring bones in this file");
    }
    else
    {
        TextHeading(Text, "tuning");
        TuningLine(Text, Shown->Row == Tune_Stiffness, "stiffness", "x %.1f", Tuning->Stiffness);
        TuningLine(Text, Shown->Row == Tune_Damping, "damping", "x %.1f", Tuning->Damping);
        TuningLine(Text, Shown->Row == Tune_MaxAngle, "max angle", "%.0f deg", Tuning->MaxAngle * 180.0 / PI);
        TuningLine(Text, Shown->Row == Tune_Inherit, "inherit", "%.1f", Tuning->Inherit);
        DrawChainMath(Text, State, Shown->Chain);
    }

    TextHeading(Text, "keys");
    TextLine(Text, "drag with the mouse to pull");
    TextLine(Text, "1 rest  2 idle  3 hop  4 turn");
    TextLine(Text, "P jiggle  V bones  R reset");
    TextLine(Text, "Tab pick  [ ] change  D defaults");
    TextLine(Text, ", . chain  Space pause  N step");
    TextLine(Text, "arrows orbit  Z X zoom");
    TextLine(Text, "H hide  - = text size  Esc quit");

    EndText(Text);
}
