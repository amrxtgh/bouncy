#pragma once
#include "sim/platform/input.h"
#include "sim/render/camera.h"

#define ORBIT_RATE Radians(90.0)

// The arrow keys, held down, circle the camera around its target.
inline void
UpdateOrbit(orbit *Orbit, app_input *Input, f64 dt)
{
    if(Input->Keys[Key_Left].EndedDown) {Orbit->Yaw -= ORBIT_RATE * dt;}
    if(Input->Keys[Key_Right].EndedDown) {Orbit->Yaw += ORBIT_RATE * dt;}
    if(Input->Keys[Key_Up].EndedDown) {Orbit->Pitch += ORBIT_RATE * dt;}
    if(Input->Keys[Key_Down].EndedDown) {Orbit->Pitch -= ORBIT_RATE * dt;}
    // Stop short of straight up, where the view direction and "up" line up.
    Orbit->Pitch = Clamp(Radians(-10.0), Orbit->Pitch, Radians(85.0));
}
