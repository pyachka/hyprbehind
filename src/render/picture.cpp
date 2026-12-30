#include "picture.hpp"
#include "../gap/gap.hpp"
#include <algorithm>
#include <hyprgraphics/image/Image.hpp>
#include <src/managers/eventLoop/EventLoopManager.hpp>

namespace HyprBehind {
    void Picture::stop() {
        if (timer)
            g_pEventLoopManager->removeTimer(timer);
        timer.reset();
        video.stop();
    }

    void Picture::update() {
        if (!video.frame(error))
            return;
        w = video.size[0], h = video.size[1];
        glActiveTexture(GL_TEXTURE0);
        if (!tex)
            glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, video.pixels.data());
    }

    void Picture::release() {
        stop();
        if (tex)
            glDeleteTextures(1, &tex);
        tex = 0;
        path.clear();
    }

    void Picture::load(Gap* gap) {
        auto& look = gap->look;
        if (!reload && path == look.picture)
            return update();
        reload = false;
        release();
        error.clear();
        path = look.picture;
        if (path.empty())
            return;
        auto ext = path.substr(path.find_last_of('.') + 1);
        std::ranges::transform(ext, ext.begin(), [](unsigned char c) { return std::tolower(c); });
        if (ext == "gif" || ext == "mp4" || ext == "webm" || ext == "mkv" || ext == "mov" || ext == "avi")
            return play(gap);
        show();
    }

    void Picture::play(Gap* gap) {
        if (!video.start(path, gap->box.w, gap->box.h)) {
            error = "mpv failed to start";
            return;
        }
        timer = makeShared<CEventLoopTimer>(
            std::chrono::milliseconds(16),
            [this, gap](auto t, void*) {
                if (!video.player)
                    return;
                bool visible = gap && !gap->gone && here(gap, gap->mon.lock());
                video.pause(!visible);
                if (visible && video.pending)
                    refresh(gap);
                t->updateTimeout(std::chrono::milliseconds(visible ? 16 : 250));
            },
            nullptr);
        g_pEventLoopManager->addTimer(timer);
    }

    void Picture::show() {
        Hyprgraphics::CImage img(path);
        auto                 s = img.success() ? img.cairoSurface() : nullptr;
        if (!s || s->size().x < 1 || cairo_image_surface_get_format(s->cairo()) > CAIRO_FORMAT_RGB24) {
            error = img.success() ? "unsupported image format" : img.getError();
            return;
        }
        w = s->size().x, h = s->size().y;
        glGenTextures(1, &tex);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, s->stride() / 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, s->data());
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_R, GL_BLUE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_B, GL_RED);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
}
