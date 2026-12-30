#pragma once
#include "video.hpp"
#include <GLES3/gl32.h>
#include <string>
#include <src/managers/eventLoop/EventLoopTimer.hpp>

namespace HyprBehind {
    struct Gap;

    struct Picture {
        Video               video;
        SP<CEventLoopTimer> timer;
        std::string         path;
        GLuint              tex = 0;
        float               w = 1, h = 1;
        std::string         error;
        bool                reload = false;

        void stop();
        void update();
        void release();
        void load(Gap* gap);

      private:
        void play(Gap* gap);
        void show();
    };
}
