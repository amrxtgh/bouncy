#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"

struct forces
{
    b32 GravityOn;
    f64 Gravity; // downward acceleration

    b32 WindOn;
    v3 Wind; // a constant force

    b32 DragOn;
    f64 Drag; // force per unit of speed, against the velocity

    b32 AttractorOn;
    v3 Attractor;
    f64 Stiffness; // force per unit of distance, toward the attractor
};

inline v3
TotalForce(forces *Forces, v3 P, v3 dP, f64 Mass)
{
    v3 Result = {};

    // Gravity grows with mass. The other forces do not.
    if(Forces->GravityOn) {Result.y -= Mass * Forces->Gravity;}
    if(Forces->WindOn) {Result = Result + Forces->Wind;}
    if(Forces->DragOn) {Result = Result - dP * Forces->Drag;}
    if(Forces->AttractorOn) {Result = Result + (Forces->Attractor - P) * Forces->Stiffness;}

    return Result;
}

inline v3
AccelerationAt(forces *Forces, v3 P, v3 dP, f64 Mass)
{
    return TotalForce(Forces, P, dP, Mass) * (1.0 / Mass);
}

// Kinetic plus potential energy. Without drag or collisions this should stay constant.
inline f64
Energy(forces *Forces, v3 P, v3 dP, f64 Mass)
{
    f64 Result = 0.5 * Mass * Inner(dP, dP);

    if(Forces->GravityOn) {Result += Mass * Forces->Gravity * P.y;}
    if(Forces->WindOn) {Result -= Inner(Forces->Wind, P);}
    if(Forces->AttractorOn)
    {
        v3 Offset = P - Forces->Attractor;
        Result += 0.5 * Forces->Stiffness * Inner(Offset, Offset);
    }

    return Result;
}
