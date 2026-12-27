#include <math.h>
#include <stdio.h>

#include "core/collision/bodies.h"
#include "core/collision/box.h"

int
main(void)
{
    box Box = {{-1.0, 0.0, -1.0}, {1.0, 2.0, 1.0}};

    // A bounce reflects the velocity, scaled by the restitution
    body Body = {};
    SetMass(&Body, 1.0);
    Body.P = {0.0, -0.5, 0.0};
    Body.dP = {0.0, -4.0, 0.0};
    BounceInBox(Box, &Body, 0.5, 0.0);
    Assert(NearlyEqual(Body.P.y, Body.Radius));
    Assert(NearlyEqual(Body.dP.y, 2.0));

    // A slow impact stops
    Body.P = {0.0, 0.0, 0.0};
    Body.dP = {0.0, -0.1, 0.0};
    BounceInBox(Box, &Body, 0.5, 0.5);
    Assert(Body.dP.y == 0.0);

    // Every wall keeps the whole body inside
    Body.P = {5.0, 5.0, -5.0};
    Body.dP = {1.0, 1.0, -1.0};
    BounceInBox(Box, &Body, 1.0, 0.0);
    Assert(NearlyEqual(Body.P.x, 1.0 - Body.Radius));
    Assert(NearlyEqual(Body.P.y, 2.0 - Body.Radius));
    Assert(NearlyEqual(Body.P.z, -1.0 + Body.Radius));
    Assert((Body.dP.x < 0.0) && (Body.dP.y < 0.0) && (Body.dP.z > 0.0));

    // Two bodies: momentum is kept and they separate
    body A = {};
    body B = {};
    SetMass(&A, 4.0);
    SetMass(&B, 1.0);
    B.P = {0.2, 0.0, 0.0};
    A.dP = {1.0, 0.0, 0.0};
    B.dP = {-1.0, 0.0, 0.0};
    v3 Before = A.dP * A.Mass + B.dP * B.Mass;
    CollideBodies(&A, &B, 1.0, 0.0);
    v3 After = A.dP * A.Mass + B.dP * B.Mass;
    Assert(Length(After - Before) < 1e-9);
    Assert(Length(B.P - A.P) >= A.Radius + B.Radius - 1e-9);
    // With restitution 1 they leave as fast as they came, and the light one turns around
    Assert(NearlyEqual(B.dP.x - A.dP.x, 2.0));
    Assert(B.dP.x > 0.0);

    printf("all box tests passed\n");
    return 0;
}
