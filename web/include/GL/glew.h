#pragma once
// The web build uses the browser's OpenGL ES 3 entry points.
#include <GLES3/gl3.h>

#define glClearDepth glClearDepthf
// WebGL sets multisampling at context creation. It has no runtime switch.
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif
inline void web_disable(GLenum capability) {
    if (capability != GL_MULTISAMPLE) glDisable(capability);
}
#define glDisable web_disable
