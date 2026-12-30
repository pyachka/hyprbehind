#include "painter.hpp"
#include "shaders.hpp"
#include <GLES2/gl2ext.h>
#include <algorithm>
#include <cstdio>

namespace HyprBehind {
    bool Painter::doors(GLuint target, GLuint back, const Slit& s, const std::vector<Slit>& cuts) {
        GLuint q = program(DESKTOP);
        if (!q)
            return false;
        start(target, q, s);
        GLfloat rects[16 * 4]{}, styles[16 * 4]{};
        int     count = std::min<int>(16, cuts.size());
        for (int i = 0; i < count; i++) {
            rects[4 * i]      = cuts[i].cut;
            rects[4 * i + 1]  = cuts[i].half_;
            rects[4 * i + 2]  = cuts[i].top;
            rects[4 * i + 3]  = cuts[i].bottom;
            styles[4 * i]     = cuts[i].dx;
            styles[4 * i + 1] = cuts[i].dy;
            styles[4 * i + 2] = cuts[i].radius;
            styles[4 * i + 3] = cuts[i].shade;
        }
        glUniform1i(glGetUniformLocation(q, "count"), count);
        glUniform4fv(glGetUniformLocation(q, "cuts[0]"), count, rects);
        glUniform4fv(glGetUniformLocation(q, "styles[0]"), count, styles);
        glActiveTexture(GL_TEXTURE0);
        glBindSampler(0, 0);
        glBindTexture(GL_TEXTURE_2D, back);
        glUniform1i(glGetUniformLocation(q, "back"), 0);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        return true;
    }

    bool Painter::cover(GLuint target, GLuint back, const Slit& s) {
        GLuint q = program(COVER);
        if (!q)
            return false;
        start(target, q, s);
        glActiveTexture(GL_TEXTURE0);
        glBindSampler(0, 0);
        glBindTexture(GL_TEXTURE_2D, back);
        glUniform1i(glGetUniformLocation(q, "back"), 0);
        glUniform1f(glGetUniformLocation(q, "full"), back ? 1 : 0);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        return true;
    }

    bool Painter::fill(GLuint target, const Slit& s, const Fill& f) {
        bool   ext = !f.picture && s.external;
        GLuint q   = program(ext ? BACKGROUND_EXTERNAL : BACKGROUND);
        if (!q)
            return false;
        start(target, q, s);
        glEnable(GL_SCISSOR_TEST);
        glScissor(std::max(0.f, f.x), std::max(0.f, f.y), f.w + 1, f.h + 1);
        glActiveTexture(GL_TEXTURE0);
        glBindSampler(0, 0);
        glBindTexture(ext ? GL_TEXTURE_EXTERNAL_OES : GL_TEXTURE_2D, f.picture ? f.picture : s.wall);
        glUniform1i(glGetUniformLocation(q, "wall"), 0);
        float k = std::max(f.w / f.pw, f.h / f.ph), w = f.pw * k, h = f.ph * k;
        if (f.picture)
            glUniform4f(glGetUniformLocation(q, "layer"), f.x + (f.w - w) / 2, f.y + (f.h - h) / 2, w, h);
        else
            glUniform4f(glGetUniformLocation(q, "layer"), s.lx, s.ly, s.lw, s.lh);
        glUniform2f(glGetUniformLocation(q, "look"), (f.picture || s.wall) ? f.solid : 1, f.blur);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glDisable(GL_SCISSOR_TEST);
        return true;
    }

    void Painter::release() {
        for (auto& q : prog) {
            if (q)
                glDeleteProgram(q);
            q = 0;
        }
    }

    void Painter::start(GLuint target, GLuint q, const Slit& s) {
        glBindFramebuffer(GL_FRAMEBUFFER, target);
        glViewport(0, 0, s.w, s.h);
        for (auto c : {GL_BLEND, GL_SCISSOR_TEST, GL_DEPTH_TEST, GL_STENCIL_TEST, GL_CULL_FACE})
            glDisable(c);
        glUseProgram(q);
        glUniform4f(glGetUniformLocation(q, "style"), s.dx, s.dy, s.radius, s.shade);
        glUniform2f(glGetUniformLocation(q, "bounds"), s.top, s.bottom);
        glUniform2f(glGetUniformLocation(q, "canvas"), s.w, s.h);
        glUniform4f(glGetUniformLocation(q, "slit"), s.cut, s.half_, s.shade, 0);
    }

    static GLuint compile(GLenum type, const std::string& source) {
        const GLuint shader = glCreateShader(type);
        const char*  text   = source.c_str();
        glShaderSource(shader, 1, &text, nullptr);
        glCompileShader(shader);
        GLint ok = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char msg[1024]{};
            glGetShaderInfoLog(shader, 1023, nullptr, msg);
            fprintf(stderr, "HyprBehind %s\n", msg);
        }
        return shader;
    }

    GLuint Painter::program(Kind kind) {
        if (prog[kind] || failed)
            return prog[kind];
        std::string head = "#version 300 es\n";
        if (kind == BACKGROUND_EXTERNAL)
            head += "#extension GL_OES_EGL_image_external_essl3 : require\n#define WALL samplerExternalOES\n";
        else
            head += "#define WALL sampler2D\n";
        const char*  body = kind == DESKTOP ? Shaders::desktop : kind == COVER ? Shaders::cover : Shaders::background;
        const GLuint p    = glCreateProgram();
        for (auto shader : {compile(GL_VERTEX_SHADER, Shaders::vertex), compile(GL_FRAGMENT_SHADER, head + Shaders::common + body)}) {
            glAttachShader(p, shader);
            glDeleteShader(shader);
        }
        glLinkProgram(p);
        GLint ok = 0;
        glGetProgramiv(p, GL_LINK_STATUS, &ok);
        if (!ok) {
            glDeleteProgram(p);
            failed = true;
            return 0;
        }
        return prog[kind] = p;
    }
}
