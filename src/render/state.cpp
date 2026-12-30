#include "state.hpp"
#include <GLES2/gl2ext.h>

namespace HyprBehind {
    SavedState::SavedState() {
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &write);
        glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &unit);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &array);
        glGetIntegerv(GL_RENDERBUFFER_BINDING, &rb);
        glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &pack);
        glGetIntegerv(GL_VIEWPORT, view);
        glGetIntegerv(GL_SCISSOR_BOX, cut);
        glGetIntegerv(GL_BLEND_SRC_RGB, blend);
        glGetIntegerv(GL_BLEND_DST_RGB, blend + 1);
        glGetIntegerv(GL_BLEND_SRC_ALPHA, blend + 2);
        glGetIntegerv(GL_BLEND_DST_ALPHA, blend + 3);
        glGetIntegerv(GL_DEPTH_FUNC, &depth);
        glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
        glGetFloatv(GL_DEPTH_CLEAR_VALUE, &cleard);
        glGetBooleanv(GL_COLOR_WRITEMASK, mask);
        glGetBooleanv(GL_DEPTH_WRITEMASK, &dmask);
        for (int i = 0; i < 5; i++)
            on[i] = glIsEnabled(caps[i]);
        for (int i = 0; i < 2; i++) {
            glActiveTexture(GL_TEXTURE0 + i);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, tex + i);
            glGetIntegerv(GL_TEXTURE_BINDING_EXTERNAL_OES, ext + i);
            glGetIntegerv(GL_SAMPLER_BINDING, samp + i);
        }
        glColorMask(1, 1, 1, 1);
        glBindVertexArray(0);
    }

    SavedState::~SavedState() {
        for (int i = 0; i < 2; i++) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, tex[i]);
            glBindTexture(GL_TEXTURE_EXTERNAL_OES, ext[i]);
            glBindSampler(i, samp[i]);
        }
        glActiveTexture(unit);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, read);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, write);
        glUseProgram(prog);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, array);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, pack);
        glBindRenderbuffer(GL_RENDERBUFFER, rb);
        glViewport(view[0], view[1], view[2], view[3]);
        glScissor(cut[0], cut[1], cut[2], cut[3]);
        glBlendFuncSeparate(blend[0], blend[1], blend[2], blend[3]);
        glDepthFunc(depth);
        glClearColor(clear[0], clear[1], clear[2], clear[3]);
        glClearDepthf(cleard);
        glColorMask(mask[0], mask[1], mask[2], mask[3]);
        glDepthMask(dmask);
        for (int i = 0; i < 5; i++)
            on[i] ? glEnable(caps[i]) : glDisable(caps[i]);
    }
}
