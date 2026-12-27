// The physics math panel.
// The numbers are what the next fixed step will compute from the current state.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/scenes/game.h"
#include "sim/render/text.cpp"

internal void
DrawGameMath(text_renderer *Text, game_state *State, viewport Window, f64 dt)
{
    BeginText(Text, Window, 16);
    v3 AnchorP = GetAnchorP(State);

    if(State->Milestone == Milestone_Spring)
    {
        spring S = State->Spring;
        f64 ddP = S.Stiffness * (AnchorP.y - S.P) - S.Damping * S.dP;
        spring Next = S;
        StepSpring(&Next, AnchorP.y, dt);

        TextHeading(Text, "damped spring, semi-implicit Euler");
        TextLine(Text, "dt = %.5f  k = %.1f  c = %.1f", dt, S.Stiffness, S.Damping);
        TextLine(Text, "anchor = %7.3f", AnchorP.y);
        TextLine(Text, "p      = %7.3f   v = %7.3f", S.P, S.dP);
        TextLine(Text, "a = k(anchor - p) - c v");
        TextLine(Text, "  = %.1f*(%.3f) - %.1f*(%.3f)", S.Stiffness, AnchorP.y - S.P, S.Damping, S.dP);
        TextLine(Text, "  = %7.3f", ddP);
        TextLine(Text, "v' = v + a dt  = %7.3f", Next.dP);
        TextLine(Text, "p' = p + v' dt = %7.3f", Next.P);
    }
    else
    {
        chain *Chain = &State->Chain;
        particle Tip = Chain->Particles[Chain->Count - 1];
        particle Parent = Chain->Particles[Chain->Count - 2];
        f64 Keep = Maximum(0.0, 1.0 - Chain->Damping * dt);
        v3 Velocity = (Tip.P - Tip.OldP) * Keep;
        particle Next = Tip;
        IntegrateParticle(&Next, Chain->Gravity, Chain->Damping, dt);
        f64 Distance = Length(Tip.P - Parent.P);

        TextHeading(Text, "Verlet chain, tip particle");
        TextLine(Text, "dt = %.5f  damping = %.1f", dt, Chain->Damping);
        TextLine(Text, "p    = (%6.3f %6.3f %6.3f)", Tip.P.x, Tip.P.y, Tip.P.z);
        TextLine(Text, "old  = (%6.3f %6.3f %6.3f)", Tip.OldP.x, Tip.OldP.y, Tip.OldP.z);
        TextLine(Text, "keep = 1 - damping*dt = %.4f", Keep);
        TextLine(Text, "vel  = (p - old)*keep");
        TextLine(Text, "     = (%6.3f %6.3f %6.3f)", Velocity.x, Velocity.y, Velocity.z);
        TextLine(Text, "p'   = p + vel + g dt^2   g.y = %.2f", Chain->Gravity.y);
        TextLine(Text, "     = (%6.3f %6.3f %6.3f)", Next.P.x, Next.P.y, Next.P.z);
        TextHeading(Text, "constraint, %u passes per step", Chain->Iterations);
        TextLine(Text, "d = |p - parent| = %.4f", Distance);
        TextLine(Text, "rest = %.4f  d - rest = %+.4f", Chain->SegmentLength, Distance - Chain->SegmentLength);
        if(Chain->HasCollider)
        {
            TextLine(Text, "sphere: |p - c| = %.3f  r = %.3f",
                     Length(Tip.P - Chain->Collider.Center), Chain->Collider.Radius);
        }
    }

    EndText(Text);
}
