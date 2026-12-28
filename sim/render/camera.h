#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"

struct camera
{
    v3 Eye;
    v3 Target;
    v3 Up;
    f64 FovY;
    f64 Aspect;
    f64 Near;
    f64 Far;
};

inline mat4 ViewMatrix(camera Camera) {return LookAt(Camera.Eye, Camera.Target, Camera.Up);}
inline mat4 ProjectionMatrix(camera Camera) {return Perspective(Camera.FovY, Camera.Aspect, Camera.Near, Camera.Far);}

// A camera that circles a target point.
struct orbit
{
    f64 Yaw;
    f64 Pitch;
    f64 Distance;
    v3 Target;
};

// The direction from the target to the camera.
inline v3
OrbitDirection(orbit *Orbit)
{
    v3 Result = {cos(Orbit->Pitch) * sin(Orbit->Yaw),
                 sin(Orbit->Pitch),
                 cos(Orbit->Pitch) * cos(Orbit->Yaw)};
    return Result;
}
