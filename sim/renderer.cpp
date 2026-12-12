#include "sim/renderer.h"

#include <glad/gl.h>

#include <stdexcept>
#include <string>

namespace {

unsigned int compile_shader(GLenum type, const char* source) {
    const unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        throw std::runtime_error(std::string("shader compile failed: ") + log);
    }

    return shader;
}

}

Renderer::Renderer() {
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    const char* vertex_source = R"(
        #version 330 core

        layout (location = 0) in vec3 aPos;
        uniform mat4 uMvp;

        void main()
        {
            gl_Position = uMvp * vec4(aPos, 1.0);
        }
    )";

    const char* fragment_source = R"(
        #version 330 core

        uniform vec3 uColor;
        out vec4 FragColor;

        void main()
        {
            FragColor = vec4(uColor, 1.0);
        }
    )";

    const unsigned int vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_source);
    const unsigned int fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_source);

    program_ = glCreateProgram();
    glAttachShader(program_, vertex_shader);
    glAttachShader(program_, fragment_shader);
    glLinkProgram(program_);

    GLint linked = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[1024];
        glGetProgramInfoLog(program_, sizeof(log), nullptr, log);
        throw std::runtime_error(std::string("shader link failed: ") + log);
    }

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    mvp_location_ = glGetUniformLocation(program_, "uMvp");
    color_location_ = glGetUniformLocation(program_, "uColor");
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
    glDeleteProgram(program_);
}

void Renderer::clear() const {
    glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Renderer::draw(const std::vector<Segment>& segments, Color color, const Mat4& mvp) const {
    std::vector<float> vertices;
    vertices.reserve(segments.size() * 6);

    for (const Segment& segment : segments) {
        for (const Vec3& p : {segment.a, segment.b}) {
            vertices.push_back(static_cast<float>(p.x));
            vertices.push_back(static_cast<float>(p.y));
            vertices.push_back(static_cast<float>(p.z));
        }
    }

    if (vertices.empty()) {
        return;
    }

    glUseProgram(program_);
    glUniformMatrix4fv(mvp_location_, 1, GL_FALSE, mvp.to_gl().data());
    glUniform3f(color_location_, color.r, color.g, color.b);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
        vertices.data(),
        GL_DYNAMIC_DRAW
    );
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(vertices.size() / 3));
}
