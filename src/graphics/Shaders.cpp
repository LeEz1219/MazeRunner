#include "graphics/Shaders.hpp"
#include <stdexcept>
#include <string>
#include <vector>

/// Compile a shader and throw its diagnostic after releasing a failed object.
GLuint compile_shader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr); glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[2048]{}; glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(std::string("Shader compilation failed: ") + log);
    }
    return shader;
}

/// Link the renderer's GLSL stages; all intermediate shaders are released.
GLuint create_shader_program() {
    const char* vertex_source = R"glsl(
#version 330 core
layout(location = 0) in vec3 position;
uniform mat4 viewProjection;
layout(location = 1) in vec3 color;
out vec3 vertexColor;
// Project real wall height and billboard pixels through the same camera.
void main() { gl_Position = viewProjection * vec4(position, 1.0); vertexColor = color; }
)glsl";
    const char* fragment_source = R"glsl(
#version 330 core
in vec3 vertexColor;
out vec4 fragmentColor;
// Render opaque cell and entity colors without texture or lighting lookups.
void main() { fragmentColor = vec4(vertexColor, 1.0); }
)glsl";
    GLuint vs = 0, fs = 0, program = 0;
    try {
        vs = compile_shader(GL_VERTEX_SHADER, vertex_source);
        fs = compile_shader(GL_FRAGMENT_SHADER, fragment_source);
        program = glCreateProgram();
        glAttachShader(program, vs); glAttachShader(program, fs); glLinkProgram(program);
        GLint success = 0; glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (!success) {
            char log[2048]{}; glGetProgramInfoLog(program, sizeof(log), nullptr, log);
            throw std::runtime_error(std::string("Shader link failed: ") + log);
        }
    } catch (...) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        if (program) glDeleteProgram(program);
        throw;
    }
    glDeleteShader(vs); glDeleteShader(fs);
    return program;
}
