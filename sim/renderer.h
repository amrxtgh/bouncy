#pragma once

#include "core/geometry/lines.h"
#include "core/math/mat4.h"

#include <vector>

struct Color {
    float r;
    float g;
    float b;
};

class Renderer {
public:
    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void clear() const;
    void draw(const std::vector<Segment>& segments, Color color, const Mat4& mvp) const;

private:
    unsigned int vao_ = 0;
    unsigned int vbo_ = 0;
    unsigned int program_ = 0;
    int mvp_location_ = -1;
    int color_location_ = -1;
};
