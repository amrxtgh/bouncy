// The sandbox panel.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/scenes/sandbox.h"
#include "sim/render/text.cpp"
#include "sim/sandbox/view.h"

internal void
DrawSandboxMath(text_renderer *Text, sandbox_state *State, sandbox_view *View, viewport Window)
{
    BeginText(Text, Window, 26);
    forces *Forces = &State->Forces;

    TextHeading(Text, "%s  step %u", State->Paused ? "PAUSED" : "running", State->StepCount);
    if(State->Compare)
    {
        TextLine(Text, "comparing integrators, spring only");
        for(u32 Index = 0; Index < State->Count; ++Index)
        {
            body *Body = State->Bodies + Index;
            const char *Colors[Integrator_Count] = {"orange", "yellow", "cyan", "violet"};
            TextLine(Text, "%-19s %-6s E=%8.3f", IntegratorName((integrator)Index), Colors[Index],
                     Energy(Forces, Body->P, Body->dP, Body->Mass));
        }
    }
    else
    {
        TextLine(Text, "integrator: %s", IntegratorName(State->Integrator));
        TextLine(Text, "bodies %u  bounce %.1f  hits %s", State->Count, State->Restitution,
                 State->Collisions ? "on" : "off");
    }
    TextLine(Text, "gravity %s %.1f  wind %s  drag %s", Forces->GravityOn ? "on" : "off",
             Forces->Gravity, Forces->WindOn ? "on" : "off", Forces->DragOn ? "on" : "off");
    TextLine(Text, "attractor %s", Forces->AttractorOn ? "on" : "off");

    if(View->Selected < State->Count)
    {
        body *B = State->Bodies + View->Selected;
        v3 F = TotalForce(Forces, B->P, B->dP, B->Mass);
        TextHeading(Text, "selected body %u  mass %.3f", View->Selected, B->Mass);
        TextLine(Text, "p = (%6.2f %6.2f %6.2f)", B->P.x, B->P.y, B->P.z);
        TextLine(Text, "v = (%6.2f %6.2f %6.2f) green", B->dP.x, B->dP.y, B->dP.z);
        TextLine(Text, "F = (%6.2f %6.2f %6.2f)", F.x, F.y, F.z);
        TextLine(Text, "a = F/m            red");
        TextLine(Text, "  = (%6.2f %6.2f %6.2f)", B->ddP.x, B->ddP.y, B->ddP.z);
        TextLine(Text, "|v| = %.2f  energy = %.2f", Length(B->dP),
                 Energy(Forces, B->P, B->dP, B->Mass));
    }

    TextHeading(Text, "keys");
    TextLine(Text, "Space pause   N step    R reset");
    TextLine(Text, "F spawn  B burst  K kick  C compare");
    TextLine(Text, "Tab select  [ ] mass  , . bounce");
    TextLine(Text, "G gravity  1 2 strength  W wind");
    TextLine(Text, "D drag  A attractor  P hits");
    TextLine(Text, "I integrator  V arrows  arrows orbit");
    TextLine(Text, "H hide  - = text size  Esc quit");

    EndText(Text);
}
