// The rotation lab's math panel.
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/scenes/lab.h"
#include "sim/render/text.cpp"

internal void
MatrixLines(text_renderer *Text, const char *Label, mat3 M)
{
    TextHeading(Text, "%s", Label);
    for(u32 Row = 0; Row < 3; ++Row)
    {
        TextLine(Text, "  [%7.3f %7.3f %7.3f]", M.E[Row][0], M.E[Row][1], M.E[Row][2]);
    }
}

internal void
QuatLine(text_renderer *Text, const char *Label, quat Q)
{
    TextLine(Text, "%s (%6.3f, %6.3f, %6.3f, %6.3f)", Label, Q.w, Q.x, Q.y, Q.z);
}

internal void
DrawLabMath(text_renderer *Text, lab_state *Lab, viewport Window)
{
    BeginText(Text, Window, 26);

    mat3 R = GetRotation(Lab);
    v3 Corner = {0.5, 0.5, 0.5};
    v3 Moved = R * Corner;

    if(Lab->HasStep)
    {
        v3 A = Lab->StepAxis;
        TextHeading(Text, "last step: %.2f deg about (%g %g %g)", Lab->StepAngle * 180.0 / PI, A.x, A.y, A.z);
    }
    else
    {
        TextHeading(Text, "no step yet: press X, Y, Z or Space");
    }

    if(Lab->Mode == Rotation_Matrix)
    {
        TextLine(Text, "R = R_step * R_before");
        if(Lab->HasStep)
        {
            MatrixLines(Text, "R_step", AxisAngle3(Lab->StepAxis, Lab->StepAngle));
            MatrixLines(Text, "R_before", Lab->MatrixBefore);
        }
        MatrixLines(Text, "R", R);
        TextLine(Text, "det(R) = %.9f", Determinant(R));
    }
    else
    {
        TextLine(Text, "q = normalize(q_step * q_before)");
        TextLine(Text, "      (     w,      x,      y,      z)");
        if(Lab->HasStep)
        {
            QuatLine(Text, "step  ", AxisAngleQuat(Lab->StepAxis, Lab->StepAngle));
            QuatLine(Text, "before", Lab->QuatBefore);
        }
        QuatLine(Text, "q     ", Lab->Quat);
        TextLine(Text, "|q| = %.12f", Norm(Lab->Quat));
        MatrixLines(Text, "R from q", R);
    }

    TextLine(Text, "error = %.2e", RotationError(Lab));
    TextLine(Text, "corner v = (0.5, 0.5, 0.5)");
    TextLine(Text, "R * v    = (%.3f, %.3f, %.3f)", Moved.x, Moved.y, Moved.z);

    EndText(Text);
}
