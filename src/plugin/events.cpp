#include "events.hpp"
#include "../gap/animation.hpp"
#include "../render/decoration.hpp"
#include <src/desktop/view/window/Window.hpp>
#include <src/event/EventBus.hpp>
#include <src/output/Monitor.hpp>
#include <src/render/OpenGL.hpp>
#include <src/render/Renderer.hpp>

namespace HyprBehind {
    static std::vector<CHyprSignalListener> listeners;

    static void onFrame(PHLMONITOR m) {
        std::erase_if(parties, [&](auto& p) { return !p->mon || p->mon.lock() == m; });
        for (auto& g : gaps)
            animate(g.get(), m);
        std::erase_if(gaps, [](auto& g) { return g->retired; });
    }

    static void onClose(PHLWINDOW w) {
        for (auto& slot : gaps) {
            auto gap = slot.get();
            if (gap->gone || gap->win.lock() != w)
                continue;
            bool seen = here(gap, gap->mon.lock());
            detach(gap);
            gap->gone = true;
            gap->last = Clock::now();
            if (!seen) {
                Render::GL::g_pHyprOpenGL->makeEGLCurrent();
                gap->drop();
                gap->picture->release();
                gap->retired = true;
            }
            refresh(gap);
        }
        std::erase_if(gaps, [](auto& g) { return g->retired; });
    }

    static void onMove(PHLWINDOW w) {
        for (auto& g : gaps)
            if (g->win.lock() == w) {
                refresh(g.get());
                g->mon = w->m_monitor;
                refresh(g.get());
            }
    }

    static void onMonitorRemoved(PHLMONITOR m) {
        Render::GL::g_pHyprOpenGL->makeEGLCurrent();
        for (auto& g : gaps)
            if (g->mon.lock() == m) {
                g->drop();
                g->picture->release();
                g->retired = g->gone;
            }
        std::erase_if(gaps, [](auto& g) { return g->retired; });
    }

    void connectEvents() {
        auto& ev = Event::bus()->m_events;
        listeners.push_back(ev.render.pre.listen(onFrame));
        listeners.push_back(ev.render.stage.listen(drawClosing));
        listeners.push_back(ev.window.close.listen(onClose));
        listeners.push_back(ev.window.moveToWorkspace.listen([](PHLWINDOW w, PHLWORKSPACE) { onMove(w); }));
        listeners.push_back(ev.monitor.removed.listen(onMonitorRemoved));
    }

    void disconnectEvents() {
        listeners.clear();
    }

    void releaseGaps() {
        Render::GL::g_pHyprOpenGL->makeEGLCurrent();
        for (auto& g : gaps) {
            detach(g.get());
            refresh(g.get());
            g->drop();
            g->picture->release();
        }
        // without this Hyprland crashes when the plugin is unloaded
        g_pHyprRenderer->context().m_pass.removeAllOfType("HyprBehind");
        gaps.clear();
        parties.clear();
        paint.release();
    }
}
