#pragma once
#include <glad/gl.h>
#include "core/utils/types.h"

// What the line and text renderers share.

struct color
{
    f32 R, G, B;
};

global_variable const color ColorGrey = {0.35f, 0.35f, 0.40f};
global_variable const color ColorRed = {1.00f, 0.30f, 0.30f};
global_variable const color ColorWhite = {0.95f, 0.95f, 0.95f};
global_variable const color ColorYellow = {1.00f, 0.85f, 0.20f};

global_variable const color ColorGreen = {0.30f, 1.00f, 0.30f};
global_variable const color ColorBlue = {0.30f, 0.50f, 1.00f};

internal inline GLuint
CompileShader(GLenum Type, const char *Source)
{
    GLuint Shader = glCreateShader(Type);
    glShaderSource(Shader, 1, &Source, 0);
    glCompileShader(Shader);
    return Shader;
}
