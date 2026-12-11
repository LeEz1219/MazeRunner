#pragma once

#include <GL/glew.h>

GLuint compile_shader(GLenum type, const char* source);
GLuint create_shader_program();
