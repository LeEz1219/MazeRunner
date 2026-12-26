#pragma once

#include <GL/glew.h>

GLuint compile_shader(GLenum type, const char* source);
GLuint create_shader_program();
#include <vector>

// Upload top-to-bottom RGBA8 artwork with no filtering across pixel or tile edges.
GLuint upload_texture(int width, int height, const std::vector<unsigned char>& rgba);
