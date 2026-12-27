#pragma once
#include "core/utils/types.h"
#include "core/math/math.h"

// The rotation lab. Input and time come in; nothing here touches the screen.

#define LAB_SPIN_RATE Radians(45.0)

enum rotation_mode
{
    Rotation_Matrix,
    Rotation_Quaternion,
};

struct lab_state
{
    // Only the representation named by Mode is current.
    rotation_mode Mode;
    mat3 Matrix;
    quat Quat;

    b32 Spinning;

    // The latest step and the value it started from, for the math panel.
    b32 HasStep;
    v3 StepAxis;
    f64 StepAngle;
    mat3 MatrixBefore;
    quat QuatBefore;
};

inline void
ResetOrientation(lab_state *Lab)
{
    Lab->Matrix = Identity3();
    Lab->Quat = IdentityQuat();
    Lab->HasStep = false;
}

inline void
InitializeLab(lab_state *Lab)
{
    *Lab = {};
    ResetOrientation(Lab);
}

inline mat3
GetRotation(lab_state *Lab)
{
    return (Lab->Mode == Rotation_Matrix) ? Lab->Matrix : ToMat3(Lab->Quat);
}

// Converts the current value, so the orientation never jumps.
inline void
SetRotationMode(lab_state *Lab, rotation_mode Mode)
{
    if(Mode != Lab->Mode)
    {
        if(Mode == Rotation_Quaternion)
        {
            Lab->Quat = QuatFromMat3(Lab->Matrix);
        }
        else
        {
            Lab->Matrix = ToMat3(Lab->Quat);
        }
        Lab->Mode = Mode;
        Lab->HasStep = false;
    }
}

// One step about a world-space axis. The step multiplies on the left.
inline void
RotateOrientation(lab_state *Lab, v3 Axis, f64 Angle)
{
    Lab->HasStep = true;
    Lab->StepAxis = Axis;
    Lab->StepAngle = Angle;
    Lab->MatrixBefore = Lab->Matrix;
    Lab->QuatBefore = Lab->Quat;

    if(Lab->Mode == Rotation_Matrix)
    {
        Lab->Matrix = AxisAngle3(Axis, Angle) * Lab->Matrix;
    }
    else
    {
        Lab->Quat = Normalize(AxisAngleQuat(Axis, Angle) * Lab->Quat);
    }
}

// How far the current representation is from a valid rotation.
// Quaternion: | |q| - 1 |. Matrix: largest entry of (R^T R - I).
inline f64
RotationError(lab_state *Lab)
{
    f64 Result = 0.0;

    if(Lab->Mode == Rotation_Quaternion)
    {
        Result = fabs(Norm(Lab->Quat) - 1.0);
    }
    else
    {
        mat3 Gram = Transpose(Lab->Matrix) * Lab->Matrix;
        for(u32 Row = 0; Row < 3; ++Row)
        {
            for(u32 Col = 0; Col < 3; ++Col)
            {
                f64 Expected = (Row == Col) ? 1.0 : 0.0;
                Result = Maximum(Result, fabs(Gram.E[Row][Col] - Expected));
            }
        }
    }

    return Result;
}

inline void
StepLab(lab_state *Lab, f64 dt)
{
    if(Lab->Spinning)
    {
        RotateOrientation(Lab, {0.0, 1.0, 0.0}, LAB_SPIN_RATE * dt);
    }
}
