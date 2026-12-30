#include "animation.hpp"
#include "../render/pass.hpp"
#include <src/output/Monitor.hpp>
#include <src/render/OpenGL.hpp>
#include <src/render/Renderer.hpp>

namespace HyprBehind {
    void animate(Gap* gap, PHLMONITOR m) {
        if (gap->mon.lock() != m)
            return;
        if (!here(gap, m)) {
            gap->last = Clock::now();
            if (gap->shut && (gap->doors || gap->cover || gap->fill || gap->back.fb || gap->desk.fb)) {
                Render::GL::g_pHyprOpenGL->makeEGLCurrent();
                gap->drop();
            }
            return;
        }
        auto& g  = *gap;
        auto  t  = Clock::now();
        float dt = std::clamp(std::chrono::duration<float>(t - g.last).count(), 0.f, .05f);
        g.last   = t;
        g.moving = false;
        place(gap, m);
        dt *= gap->look.speed;
        g.open.goal = g.shut || g.gone ? 0 : 1;
        if (g.open.goal > 0)
            g.open.step(dt, 90, 17);
        else
            g.open.step(dt, 170, 26);
        if (g.open.at < 0)
            g.open.at = g.open.speed = 0;
        if (g.moving || !g.open.still()) {
            g.moving = true;
            g_pHyprRenderer->damageBox(CBox{m->m_position, m->m_size}, true);
        } else if (g.open.at > 0)
            g_pHyprRenderer->damageBox(CBox{m->m_position, m->m_size}, true);
        if (g.gone && g.open.at < .002f) {
            Render::GL::g_pHyprOpenGL->makeEGLCurrent();
            g.drop();
            gap->picture->release();
            gap->retired = true;
            g_pHyprRenderer->damageMonitor(m);
        }
    }

    void drawClosing(const Event::SRenderStageEvent& e) {
        if (!e.context || !usable(e.context->get()))
            return;
        if (e.stage != RENDER_POST_WINDOWS)
            return;
        auto& ctx = e.context->get();
        for (auto& slot : gaps) {
            auto gap = slot.get();
            if (!here(gap, e.monitor))
                continue;
            if (gap->moving)
                refresh(gap);
            const bool parted = std::ranges::any_of(parties, [&](auto& p) { return p->mon.lock() == e.monitor && p->space == gap->space; });
            if (gap->gone && gap->open.at > 0 && !parted)
                part(slot, ctx, e.monitor);
        }
    }
}
