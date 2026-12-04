#pragma once

#ifdef __EMSCRIPTEN__
    #define GLFW_INCLUDE_ES3
#else
    #ifndef GL_GLEXT_PROTOTYPES
        #define GL_GLEXT_PROTOTYPES 1
    #endif
#endif

#include <GLFW/glfw3.h>
#include <iostream>

inline void glCheck(const char* where) {
#ifndef NDEBUG
    for (GLenum e; (e = glGetError()) != GL_NO_ERROR; )
        std::cerr << "[GL ERROR] 0x" << std::hex << e << std::dec
                  << " at " << where << "\n";
#else
    (void)where;
#endif
}