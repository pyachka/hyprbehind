#pragma once
#include <GLES3/gl32.h>

namespace HyprBehind {
    struct Canvas {
        GLuint tex = 0, fb = 0;
        int    w = 0, h = 0;
        void   copy(GLint from, int width, int height);
        void   drop();
    };
}
