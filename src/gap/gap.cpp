#include "gap.hpp"
#include <src/desktop/view/window/Window.hpp>
#include <src/desktop/view/window/WindowPresentation.hpp>
#include <src/managers/fullscreen/FullscreenController.hpp>
#include <src/output/Monitor.hpp>
#include <src/render/Renderer.hpp>

namespace HyprBehind {
    void Gap::drop() {
        desk.drop();
        back.drop();
        doors.reset();
        cover.reset();
        fill.reset();
    }

    bool here(Gap* gap, PHLMONITOR m) {
        if (!gap || !m || gap->mon.lock() != m)
            return false;
        if (gap->gone)
            return true;
        auto w = gap->win.lock();
        if (!w || !w->m_workspace)
            return false;
        if (w->m_workspace->addressableName().starts_with("special:") && m->m_activeSpecialWorkspace != w->m_workspace)
            return false;
        if (!w->mapped() || w->isHidden() || !w->presentation().visibleOnMonitor(m))
            return false;
        const auto pr = w->presentation().renderPresentation();
        return workspaceShown(w->m_workspace->visible(), pr.workspaceOffsetAnimating, pr.workspaceAlpha);
    }

    bool raised(Gap* gap) {
        auto w = gap->win.lock();
        return gap->gone || (w && (!Fullscreen::controller()->hasFullscreen(w->m_workspace) || w->shouldRenderOverFullscreen()));
    }

    static float half(Gap* gap) {
        return std::clamp(gap->open.at, 0.f, 1.f) * gap->fade * gap->wide * .5f;
    }

    Slit slit(Gap* gap, PHLMONITOR m) {
        Slit s;
        s.w = m->m_pixelSize.x, s.h = m->m_pixelSize.y;
        if (m->m_transform % 2)
            std::swap(s.w, s.h);
        s.cut    = std::round(gap->from + gap->wide * .5);
        s.half_  = half(gap);
        s.shade  = gap->look.shade;
        s.dx     = gap->look.dx;
        s.dy     = gap->look.dy;
        s.radius = gap->wide * .5f;
        s.top    = gap->box.y;
        s.bottom = gap->box.y + gap->box.h;
        return s;
    }

    void place(Gap* gap, PHLMONITOR m) {
        auto w = gap->win.lock();
        if (!w || gap->gone)
            return;
        gap->space = w->m_workspace.get();
        auto pr    = w->presentation().renderPresentation();
        auto c     = w->getWindowMainSurfaceBox();
        c.translate(pr.workspaceOffset + pr.floatingOffset - m->m_position).scale(m->m_scale);
        if (std::abs(c.x - gap->box.x) + std::abs(c.w - gap->box.w) + std::abs(c.y - gap->box.y) + std::abs(c.h - gap->box.h) > .02)
            gap->moving = true;
        const float fade = std::clamp(pr.workspaceAlpha, 0.f, 1.f);
        if (fade != gap->fade)
            gap->moving = true;
        gap->fade = fade;
        gap->box  = c;
        gap->from = std::clamp((float)c.x, 0.f, (float)m->m_pixelSize.x);
        gap->wide = std::clamp((float)(c.x + c.w), 0.f, (float)m->m_pixelSize.x) - gap->from;
    }

    CBox area(Gap* gap, PHLMONITOR m) {
        return gap->box.copy().scale(1 / m->m_scale).round();
    }

    void refresh(Gap* gap) {
        if (gap)
            if (auto m = gap->mon.lock())
                g_pHyprRenderer->damageMonitor(m);
    }
}
