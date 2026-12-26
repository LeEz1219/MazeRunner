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
out vec2 gridPosition;
// Project real wall height and billboard pixels through the same camera.
void main() { gl_Position = viewProjection * vec4(position, 1.0); vertexColor = color; gridPosition = position.xy; }
)glsl";
    const char* fragment_source = R"glsl(
#version 330 core
#ifdef GL_ES
precision highp int;
precision highp sampler2D;
#endif
in vec3 vertexColor;
in vec2 gridPosition;
out vec4 fragmentColor;
uniform int renderMode;
uniform sampler2D artwork;
uniform sampler2D cells;
uniform vec3 lightColor;
uniform vec3 wallColor;
uniform vec3 floorColor;
uniform vec4 artRect;

// Each RGBA8 texel carries atlas column, atlas row, decoration and light offset.
ivec4 tileAt(ivec2 cell) {
    if (any(lessThan(cell,ivec2(0))) || any(greaterThanEqual(cell,textureSize(cells,0))))
        return ivec4(0, -1, 0, 0);
    return ivec4(texelFetch(cells,cell,0)*255.0 + 0.5);
}
vec4 frame(ivec2 tile, ivec2 local) {
    return texelFetch(artwork,tile*ivec2(24,40)+local+ivec2(0,10),0);
}
vec4 terrain() {
    ivec2 cell = ivec2(floor(gridPosition));
    vec2 relative = fract(gridPosition)*24.0;
    ivec2 pixel = ivec2(relative);
    ivec4 here = tileAt(cell);
    // Below four screen pixels per cell, use the material averages. Single
    // atlas texels would make paths disappear as the camera moves.
    if (renderMode==3) {
        if (here.y<0) discard;
        if (here.z==7) return vec4(0.13,1.0,0.62,1.0);
        return vec4(here.y<8 ? wallColor : floorColor,1.0);
    }
    // Only the next wall's raised cap can overlap this floor pixel.
    ivec4 south = ivec4(0,-1,0,0);
    if (pixel.y>=14) south = tileAt(cell+ivec2(0,1));
    bool raised = pixel.y>=18 && south.y>=0 && south.y<8;
    vec4 base = vec4(0);
    if (raised) base = frame(south.xy,pixel-ivec2(0,24));
    else if (here.y>=0) base = frame(here.xy,pixel);

    // Screen-blend the nearest sconce or gate, then place its opaque pixels.
    if (here.w>0) {
        int code = (here.w-1)%32;
        vec2 origin = vec2(code%5-2,code/5-2)*24.0 + vec2(12,16);
        float glow = 0.55*max(0.0,1.0-length(relative-origin)/36.0);
        vec3 tint = here.w>32 ? vec3(0.13,1.0,0.62) : lightColor;
        base.rgb += (1.0-base.rgb)*glow*tint;
    }
    // Fixtures extend up to three pixels below their blocks. The exit
    // arch and foliage may instead start above the next cell.
    int object = here.z;
    if (pixel.y<3) {
        int north = tileAt(cell-ivec2(0,1)).z;
        if (north==1 || north==2) { object=north; pixel.y+=24; }
    } else if (south.z>2) { object=south.z; pixel.y-=24; }
    if (object>0) {
        vec4 detail = frame(ivec2(object-1,16),pixel);
        if (detail.a>0.5) return detail;
    }
    if (base.a<0.5) discard;
    return base;
}
void main() {
    if (renderMode==0) fragmentColor = vec4(vertexColor,1.0);
    else if (renderMode==2) {
        vec2 uv = (gl_FragCoord.xy-artRect.xy)/artRect.zw;
        fragmentColor = texture(artwork,vec2(uv.x,1.0-uv.y));
    } else fragmentColor = terrain();
}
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

/// Allocate an immutable-size, nearest-neighbor texture for the current GL context.
GLuint upload_texture(int width, int height, const std::vector<unsigned char>& rgba) {
    if (width<=0 || height<=0 || rgba.size()!=std::size_t(width)*height*4)
        throw std::invalid_argument("Incorrect RGBA texture dimensions.");
    GLuint texture=0;
    glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
    glBindTexture(GL_TEXTURE_2D,0);
    if (!texture || glGetError()!=GL_NO_ERROR) {
        glDeleteTextures(1,&texture);
        throw std::runtime_error("Unable to allocate graphics texture.");
    }
    return texture;
}
