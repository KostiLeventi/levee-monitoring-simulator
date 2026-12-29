#pragma once
#include <glad/glad.h>

struct Shader {
    GLuint program = 0;

    void setup() {
        const char* vertexSource = R"(#version 330 core
layout (location = 0) in vec2 position;
void main() { gl_Position = vec4(position, 0.0, 1.0); }
)";
        const char* fragmentSource = R"(#version 330 core
uniform vec3 color;
out vec4 result;
void main() { result = vec4(color, 1.0); }
)";
        GLuint vs = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vs, 1, &vertexSource, nullptr);
        glCompileShader(vs);

        GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fs, 1, &fragmentSource, nullptr);
        glCompileShader(fs);

        program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);
        glDeleteShader(vs);
        glDeleteShader(fs);
    }

    void setColor(float r, float g, float b) {
        glUseProgram(program);
        glUniform3f(glGetUniformLocation(program, "color"), r, g, b);
    }
};