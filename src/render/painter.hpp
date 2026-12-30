#pragma once
#include "../gap/geometry.hpp"
#include <GLES3/gl32.h>
#include <string>
#include <vector>

namespace HyprBehind {
    struct Slit : Cut {
        float  w = 0, h = 0;
        float  shade = 1;
        float  lx = 0, ly = 0, lw = 1, lh = 1;
        GLuint wall     = 0;
        bool   external = false;
    };

    class Painter {
      public:
        struct Fill {
            float  x = 0, y = 0, w = 0, h = 0;
            float  solid = 1, blur = 0;
            GLuint picture = 0;
            float  pw = 1, ph = 1;
        };

        bool failed = false;

        bool doors(GLuint target, GLuint back, const Slit& s, const std::vector<Slit>& cuts);
        bool cover(GLuint target, GLuint back, const Slit& s);
        bool fill(GLuint target, const Slit& s, const Fill& f);
        void release();

      private:
        enum Kind { DESKTOP, COVER, BACKGROUND, BACKGROUND_EXTERNAL };
        GLuint prog[4]{};

        void   start(GLuint target, GLuint q, const Slit& s);
        GLuint program(Kind kind);
    };

    inline Painter paint;
}
