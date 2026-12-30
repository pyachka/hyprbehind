#include "actions.hpp"
#include "../render/decoration.hpp"
#include <cstdlib>
#include <format>
#include <sstream>
#include <src/desktop/state/WindowState.hpp>
#include <src/desktop/view/window/Window.hpp>
#include <src/desktop/view/window/WindowMetadata.hpp>
#include <src/layout/target/Target.hpp>
#include <src/output/Monitor.hpp>
#include <src/render/Renderer.hpp>

namespace HyprBehind {
    PHLWINDOW lookup(std::string_view address) {
        if (address.starts_with("0x"))
            address.remove_prefix(2);
        for (auto& w : Desktop::windowState()->windows())
            if (w && w->mapped() && std::format("{:x}", reinterpret_cast<uintptr_t>(w.get())) == address)
                return w;
        return {};
    }

    bool ours(PHLWINDOW w) {
        return std::ranges::any_of(gaps, [&](auto& g) { return !g->gone && g->win.lock() == w; });
    }

    bool setHeight(PHLWINDOW w, double fraction, double anchor) {
        auto m      = w ? w->m_monitor.lock() : nullptr;
        auto target = w ? w->layoutTarget() : nullptr;
        if (!m || !target || !target->floating())
            return false;
        auto span = verticalSpan(m->m_size.y, m->m_reservedArea.top(), m->m_reservedArea.bottom(), fraction, anchor);
        auto box  = target->position();
        box.y     = m->m_position.y + span.y;
        box.h     = span.height;
        target->setPositionGlobal(box);
        target->rememberFloatingSize({box.w, box.h});
        g_pHyprRenderer->damageMonitor(m);
        return true;
    }

    void setShut(PHLWINDOW w, bool shut) {
        for (auto& gap : gaps) {
            if (!w || gap->gone || gap->win.lock() != w)
                continue;
            gap->shut = shut;
            gap->last = Clock::now();
            if (!shut) {
                gap->mon  = w->m_monitor;
                gap->open = {};
            }
            refresh(gap.get());
        }
    }

    void setLook(PHLWINDOW w, const Profiles::Look& from) {
        auto slot = w ? attach(w) : Slot{};
        if (!slot)
            return;
        auto& look = slot->look;
        look.dx    = from.dx;
        look.dy    = from.dy;
        look.speed = std::clamp(from.speed, .1, 20.);
        look.solid = std::clamp(from.opacity, 0., 1.);
        look.blur  = std::clamp(from.blur, 0., 80.);
        look.shade = std::clamp(from.shadow, 0., 1.5);
        auto path  = from.picture;
        if (path.starts_with("~/") && getenv("HOME"))
            path = getenv("HOME") + path.substr(1);
        if (look.picture != path || !slot->picture->error.empty())
            slot->picture->reload = true;
        look.picture = path;
        refresh(slot.get());
    }

    std::string status() {
        if (gaps.empty())
            return "closed";
        std::ostringstream o;
        for (auto& gap : gaps) {
            auto& picture = *gap->picture;
            if (auto w = gap->win.lock())
                o << w->metadata().appID() << " ";
            o << (gap->gone   ? "gone"
                  : gap->shut ? "shut"
                              : "open")
              << " " << gap->open.at << " box " << gap->box.x << "," << gap->box.y << " " << gap->box.w << "x" << gap->box.h << (gap->moving ? " moving" : "")
              << (paint.failed ? " SHADER FAILED" : "");
            if (!picture.error.empty())
                o << "\nbackground failed: " << picture.error;
            o << "\n";
        }
        return o.str();
    }
}
