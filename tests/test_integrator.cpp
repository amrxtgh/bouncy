#include <math.h>
#include <stdio.h>

#include "core/physics/integrator.h"

#define DT (1.0 / 60.0)

internal body
Run(integrator Method, forces Forces, body Body, u32 Steps)
{
    for(u32 Step = 0; Step < Steps; ++Step)
    {
        IntegrateBody(Method, &Body, &Forces, DT);
    }
    return Body;
}

// Energy after ten seconds on a spring, relative to the start.
internal f64
EnergyRatio(integrator Method)
{
    forces Forces = {};
    Forces.AttractorOn = true;
    Forces.Stiffness = 4.0;

    body Start = {};
    SetMass(&Start, 1.0);
    Start.P = {2.0, 0.0, 0.0};
    Start.dP = {0.0, 0.0, 2.0};

    body End = Run(Method, Forces, Start, 600);
    return Energy(&Forces, End.P, End.dP, 1.0) / Energy(&Forces, Start.P, Start.dP, 1.0);
}

int
main(void)
{
    // Free fall for one second: y = -g/2, v = -g
    forces Gravity = {};
    Gravity.GravityOn = true;
    Gravity.Gravity = 9.81;
    body Start = {};
    SetMass(&Start, 1.0);

    for(u32 Method = 0; Method < Integrator_Count; ++Method)
    {
        body End = Run((integrator)Method, Gravity, Start, 60);
        Assert(fabs(End.dP.y + 9.81) < 1e-9);
        // The Euler methods are off by about g*dt/2 in position
        Assert(fabs(End.P.y + 4.905) < 0.1);
        if((Method == Integrator_Verlet) || (Method == Integrator_RK4))
        {
            Assert(fabs(End.P.y + 4.905) < 1e-9);
        }
    }

    // Mass does not change how fast a body falls
    body Heavy = Start;
    SetMass(&Heavy, 8.0);
    Assert(fabs(Run(Integrator_RK4, Gravity, Heavy, 60).P.y + 4.905) < 1e-9);

    // It does change what a constant force does
    forces Wind = {};
    Wind.WindOn = true;
    Wind.Wind = {8.0, 0.0, 0.0};
    Assert(fabs(Run(Integrator_RK4, Wind, Start, 60).dP.x - 8.0) < 1e-9);
    Assert(fabs(Run(Integrator_RK4, Wind, Heavy, 60).dP.x - 1.0) < 1e-9);

    // Drag slows a body down
    forces Drag = {};
    Drag.DragOn = true;
    Drag.Drag = 0.5;
    body Moving = Start;
    Moving.dP = {4.0, 0.0, 0.0};
    Assert(fabs(Run(Integrator_RK4, Drag, Moving, 60).dP.x - 4.0 * exp(-0.5)) < 1e-6);

    // On a spring: explicit Euler gains energy, the others hold it
    Assert(EnergyRatio(Integrator_Euler) > 1.5);
    Assert(fabs(EnergyRatio(Integrator_SemiImplicit) - 1.0) < 0.05);
    Assert(fabs(EnergyRatio(Integrator_Verlet) - 1.0) < 0.01);
    Assert(fabs(EnergyRatio(Integrator_RK4) - 1.0) < 1e-5);

    printf("all integrator tests passed\n");
    return 0;
}
