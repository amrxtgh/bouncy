#include <math.h>
#include <stdio.h>

#include "core/scenes/sandbox.h"
#include "sim/sandbox/controls.cpp"

global_variable sandbox_state State;
global_variable sandbox_view View;

internal void
Press(key Key, f64 *Accumulator)
{
    app_input Input = {};
    Input.Keys[Key].EndedDown = true;
    Input.Keys[Key].HalfTransitionCount = 1;
    HandleSandboxInput(&State, &View, &Input);
    RunSandbox(&State, &View, &Input, Accumulator, 0.0);
}

internal void
CheckInside(void)
{
    for(u32 Index = 0; Index < State.Count; ++Index)
    {
        body *B = State.Bodies + Index;
        f64 Slack = B->Radius - 1e-9;
        Assert((B->P.x >= State.Box.Min.x + Slack) && (B->P.x <= State.Box.Max.x - Slack));
        Assert((B->P.y >= State.Box.Min.y + Slack) && (B->P.y <= State.Box.Max.y - Slack));
        Assert((B->P.z >= State.Box.Min.z + Slack) && (B->P.z <= State.Box.Max.z - Slack));
    }
}

int
main(void)
{
    f64 Accumulator = 0.0;
    InitializeSandbox(&State);
    Assert(State.Count == 12);

    // The pool fills and then stops
    for(u32 Index = 0; Index < 20; ++Index)
    {
        Press(Key_B, &Accumulator);
    }
    Assert(State.Count == MAX_BODIES);

    // Nothing leaves the box, with every force on
    Press(Key_R, &Accumulator);
    Press(Key_W, &Accumulator);
    Press(Key_A, &Accumulator);
    Press(Key_K, &Accumulator);
    for(u32 Step = 0; Step < 600; ++Step)
    {
        StepSandbox(&State, SANDBOX_DT);
        CheckInside();
    }

    // Paused: time does nothing, N does one step
    Press(Key_Space, &Accumulator);
    u32 Steps = State.StepCount;
    app_input Idle = {};
    RunSandbox(&State, &View, &Idle, &Accumulator, 1.0);
    Assert(State.StepCount == Steps);
    Press(Key_N, &Accumulator);
    Assert(State.StepCount == Steps + 1);

    // Mass doubles, halves and stays in range
    Press(Key_R, &Accumulator);
    f64 Mass = State.Bodies[0].Mass;
    Press(Key_RightBracket, &Accumulator);
    Assert(State.Bodies[0].Mass == 2.0 * Mass);
    for(u32 Index = 0; Index < 10; ++Index)
    {
        Press(Key_LeftBracket, &Accumulator);
    }
    Assert(State.Bodies[0].Mass == MIN_MASS);

    // Comparison mode starts equal and drifts apart
    Press(Key_C, &Accumulator);
    Assert(State.Compare && (State.Count == Integrator_Count));
    Assert(Length(State.Bodies[0].P - State.Bodies[3].P) == 0.0);
    Press(Key_Space, &Accumulator);
    for(u32 Step = 0; Step < 600; ++Step)
    {
        RunSandbox(&State, &View, &Idle, &Accumulator, SANDBOX_DT);
    }
    Assert(Length(State.Bodies[Integrator_Euler].P - State.Bodies[Integrator_RK4].P) > 0.1);
    Assert(View.TrailCount == TRAIL_LENGTH);

    printf("all sandbox tests passed\n");
    return 0;
}
