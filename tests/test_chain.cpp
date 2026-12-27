#include "core/game.h"

#include <math.h>
#include <stdio.h>

#define DT (1.0 / 60.0)

// Largest relative difference between a segment's length and its rest length.
internal Real
Stretch(chain *Chain)
{
    Real Worst = 0.0;
    for(u32 Index = 1; Index < Chain->Count; ++Index)
    {
        Real Length = (Chain->Particles[Index].P - Chain->Particles[Index - 1].P).length();
        Worst = Maximum(Worst, fabs(Length / Chain->SegmentLength - 1.0));
    }
    return Worst;
}

internal b32
AllOutside(chain *Chain)
{
    b32 Result = true;
    for(u32 Index = 0; Index < Chain->Count; ++Index)
    {
        Real Distance = (Chain->Particles[Index].P - Chain->Collider.Center).length();
        if(Distance < Chain->Collider.Radius - 1e-9)
        {
            Result = false;
        }
    }
    return Result;
}

internal void
Press(button_state *Button)
{
    Button->EndedDown = true;
    Button->HalfTransitionCount = 1;
}

int
main(void)
{
    // Verlet keeps a particle's velocity when nothing acts on it
    particle Particle = {Vec3{1.0, 0.0, 0.0}, Vec3{0.0, 0.0, 0.0}};
    IntegrateParticle(&Particle, Vec3{0.0, 0.0, 0.0}, 0.0, DT);
    Assert(nearly_equal(Particle.P.x, 2.0));

    // The root sits on the anchor and segments keep their length as it moves
    chain Chain;
    InitializeChain(&Chain, 15, 0.2, Vec3{0.0, 0.0, 0.0});
    for(u32 Step = 0; Step < 300; ++Step)
    {
        Vec3 AnchorP = {sin(3.0 * Step * DT), 0.0, 0.0};
        StepChain(&Chain, AnchorP, DT);
        Assert((Chain.Particles[0].P - AnchorP).length() < 1e-9);
        Assert(Stretch(&Chain) < 0.05);
    }

    // Under gravity, a chain dragged sideways settles hanging straight down
    InitializeChain(&Chain, 10, 0.2, Vec3{0.0, 0.0, 0.0});
    Chain.Gravity = {0.0, -9.81, 0.0};
    for(u32 Step = 0; Step < 960; ++Step)
    {
        StepChain(&Chain, Vec3{Minimum(0.05 * Step, 3.0), 0.0, 0.0}, DT);
    }
    Vec3 Tip = Chain.Particles[Chain.Count - 1].P;
    Assert((fabs(Tip.x - 3.0) < 0.02) && (fabs(Tip.y + 1.8) < 0.05));
    Assert(Stretch(&Chain) < 0.05);

    // The sphere pushes points out, including one at its centre
    sphere Sphere = {Vec3{0.0, -1.0, 0.0}, 1.0};
    Assert(nearly_equal(PushOutOfSphere(Sphere, Sphere.Center).y, 0.0));
    Assert(nearly_equal(PushOutOfSphere(Sphere, Vec3{3.0, -1.0, 0.0}).x, 3.0));
    Assert(nearly_equal(PushOutOfSphere(Sphere, Vec3{0.5, -1.0, 0.0}).x, 1.0));

    // A chain draped over the sphere in 3D never ends a step inside it
    InitializeChain(&Chain, 15, 0.2, Vec3{0.0, 0.3, 0.5});
    Chain.Gravity = {0.0, -9.81, 0.0};
    Chain.HasCollider = true;
    Chain.Collider = Sphere;
    for(u32 Step = 0; Step < 600; ++Step)
    {
        Real t = Step * DT;
        StepChain(&Chain, Vec3{sin(t), 0.3, 0.5 * cos(1.3 * t)}, DT);
        Assert(AllOutside(&Chain));
        Assert(Stretch(&Chain) < 0.2);
    }

    // Every milestone runs, and damping follows the input
    game_state State;
    InitializeGame(&State);
    Real StartDamping = GetDamping(&State);

    game_input Input = {};
    Press(&Input.MoreDamping);
    HandleInput(&State, &Input);
    Assert(GetDamping(&State) > StartDamping);

    for(u32 Milestone = 0; Milestone < Milestone_Count; ++Milestone)
    {
        Input = {};
        Input.MouseX = 0.5;
        Input.MouseY = 0.5;
        Press(&Input.Milestones[Milestone]);
        HandleInput(&State, &Input);
        Assert(State.Milestone == (milestone)Milestone);

        for(u32 Step = 0; Step < 300; ++Step)
        {
            StepGame(&State, DT);
        }
        Assert(isfinite(State.Spring.P));
        for(u32 Index = 0; Index < State.Chain.Count; ++Index)
        {
            Vec3 P = State.Chain.Particles[Index].P;
            Assert(isfinite(P.x) && isfinite(P.y) && isfinite(P.z));
        }
    }

    printf("all chain tests passed\n");
    return 0;
}
