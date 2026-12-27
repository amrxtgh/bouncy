#include "core/physics/spring.h"

#include <math.h>
#include <stdio.h>

#define DT (1.0 / 60.0)

// Largest distance past the anchor over ten seconds, starting one unit below it.
internal Real
Overshoot(Real Damping)
{
    spring Spring = {-1.0, 0.0, 80.0, Damping};

    Real Worst = 0.0;
    for(u32 Step = 0; Step < 600; ++Step)
    {
        StepSpring(&Spring, 0.0, DT);
        Worst = Maximum(Worst, Spring.P);
    }
    return Worst;
}

int
main(void)
{
    // A damped spring settles on the anchor
    spring Spring = {0.0, 0.0, 80.0, 4.0};
    for(u32 Step = 0; Step < 600; ++Step)
    {
        StepSpring(&Spring, 2.0, DT);
    }
    Assert(fabs(Spring.P - 2.0) < 1e-3);
    Assert(fabs(Spring.dP) < 1e-3);

    // More damping means less overshoot
    Assert(Overshoot(1.0) > Overshoot(8.0));
    Assert(Overshoot(8.0) > Overshoot(30.0));

    // With no damping it keeps swinging and does not blow up
    Real Swing = Overshoot(0.0);
    Assert((Swing > 0.9) && (Swing < 1.2));

    printf("all spring tests passed\n");
    return 0;
}
