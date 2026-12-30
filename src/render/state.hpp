#pragma once
#include <GLES3/gl32.h>

namespace HyprBehind {
    struct SavedState {
        GLint                   read, write, prog, unit, vao, array, rb, pack, view[4], cut[4], blend[4], depth;
        GLint                   tex[2], ext[2], samp[2];
        GLfloat                 clear[4], cleard;
        GLboolean               mask[4], dmask, on[5];
        static constexpr GLenum caps[5] = {GL_BLEND, GL_SCISSOR_TEST, GL_STENCIL_TEST, GL_DEPTH_TEST, GL_CULL_FACE};
        SavedState();
        ~SavedState();
    };
}
