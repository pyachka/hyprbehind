#include "video.hpp"
#include <algorithm>

namespace HyprBehind {
    Video::~Video() {
        stop();
    }

    void Video::stop() {
        if (context)
            mpv_render_context_free(context);
        if (player)
            mpv_terminate_destroy(player);
        context = nullptr;
        player  = nullptr;
        pending = paused = false;
        pixels.clear();
    }

    void Video::pause(bool value) {
        if (!player || paused == value)
            return;
        paused   = value;
        int flag = value;
        mpv_set_property_async(player, 0, "pause", MPV_FORMAT_FLAG, &flag);
    }

    bool Video::start(const std::string& path, int width, int height) {
        stop();
        player = mpv_create();
        if (!player)
            return false;
        mpv_set_option_string(player, "vo", "libmpv");
        mpv_set_option_string(player, "audio", "no");
        mpv_set_option_string(player, "loop-file", "inf");
        mpv_set_option_string(player, "panscan", "1");
        mpv_set_option_string(player, "sub-auto", "no");
        // the scripts of mpv need LuaJIT, but inside Hyprland they would pick up its own Lua and crash
        for (auto script :
             {"load-scripts", "load-auto-profiles", "load-commands", "load-console", "load-context-menu", "load-positioning", "load-select", "load-stats-overlay", "osc", "ytdl"})
            mpv_set_option_string(player, script, "no");
        // the clipboard would wait for an answer from the compositor, which is this very thread
        mpv_set_option_string(player, "clipboard-backends", "");
        char             api[]  = MPV_RENDER_API_TYPE_SW;
        mpv_render_param init[] = {{MPV_RENDER_PARAM_API_TYPE, api}, {}};
        const char*      args[] = {"loadfile", path.c_str(), nullptr};
        if (mpv_initialize(player) < 0 || mpv_render_context_create(&context, player, init) < 0 || mpv_command_async(player, 0, args) < 0) {
            stop();
            return false;
        }
        float scale = std::min(1.f, 1280.f / std::max({1, width, height}));
        size[0]     = std::max(2, int(width * scale));
        size[1]     = std::max(2, int(height * scale));
        pixels.resize(size[0] * size[1] * 4);
        mpv_set_wakeup_callback(player, [](void* p) { static_cast<Video*>(p)->pending = true; }, this);
        mpv_render_context_set_update_callback(context, [](void* p) { static_cast<Video*>(p)->pending = true; }, this);
        return true;
    }

    bool Video::frame(std::string& error) {
        if (!player)
            return false;
        while (auto e = mpv_wait_event(player, 0)) {
            if (e->event_id == MPV_EVENT_NONE)
                break;
            if (e->event_id == MPV_EVENT_END_FILE || e->error < 0) {
                error = "mpv could not play the file";
                stop();
                return false;
            }
        }
        if (!pending.exchange(false) || !(mpv_render_context_update(context) & MPV_RENDER_UPDATE_FRAME))
            return false;
        char             format[] = "rgb0";
        size_t           stride   = size[0] * 4;
        int              block    = 0;
        mpv_render_param params[] = {{MPV_RENDER_PARAM_SW_SIZE, size},
                                     {MPV_RENDER_PARAM_SW_FORMAT, format},
                                     {MPV_RENDER_PARAM_SW_STRIDE, &stride},
                                     {MPV_RENDER_PARAM_SW_POINTER, pixels.data()},
                                     {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &block},
                                     {}};
        return mpv_render_context_render(context, params) >= 0;
    }
}
