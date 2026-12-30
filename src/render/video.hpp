#pragma once
#include <mpv/client.h>
#include <mpv/render.h>
#include <atomic>
#include <string>
#include <vector>

namespace HyprBehind {
    struct Video {
        mpv_handle*                player  = nullptr;
        mpv_render_context*        context = nullptr;
        std::atomic_bool           pending{false};
        std::vector<unsigned char> pixels;
        int                        size[2]{};
        bool                       paused = false;

        ~Video();
        void stop();
        void pause(bool value);
        bool start(const std::string& path, int width, int height);
        bool frame(std::string& error);
    };
}
