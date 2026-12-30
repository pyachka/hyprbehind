#include "pointer.hpp"
#include "../gap/actions.hpp"
#include "../plugin/handle.hpp"
#include <optional>
#include <ranges>
#include <src/desktop/state/ViewHitTester.hpp>
#include <src/desktop/state/WindowState.hpp>
#include <src/desktop/view/window/Window.hpp>
#include <src/managers/SeatManager.hpp>
#include <src/managers/fullscreen/FullscreenController.hpp>
#include <src/managers/input/InputManager.hpp>
#include <src/output/Monitor.hpp>
#include <src/plugins/HookSystem.hpp>
#include <src/protocols/core/Compositor.hpp>

namespace HyprBehind {
    using WindowAt  = PHLWINDOW (*)(const Desktop::CViewHitTester*, const Vector2D&, uint16_t, PHLWINDOW, PHLWORKSPACE);
    using SurfaceAt = SP<CWLSurfaceResource> (*)(const Desktop::CViewHitTester*, const Vector2D&, PHLWINDOW, Vector2D&);
    using Focus     = void (*)(CSeatManager*, SP<CWLSurfaceResource>, const Vector2D&);
    using Motion    = void (*)(CSeatManager*, uint32_t, const Vector2D&);
    static std::vector<CFunctionHook*> hooks;
    static CFunctionHook *             hookWindow = nullptr, *hookSurface = nullptr, *hookFocus = nullptr, *hookMotion = nullptr;

    static bool beneath(PHLWINDOW w, PHLWINDOW top) {
        if (!w || !top || w == top || w->m_workspace != top->m_workspace || (w->m_state & Desktop::View::WINDOW_STATE_PINNED))
            return false;
        if (w->isFloating() != top->isFloating())
            return top->isFloating();
        for (auto& x : Desktop::windowState()->windows()) {
            if (x == w)
                return true;
            if (x == top)
                return false;
        }
        return false;
    }

    struct Openings {
        PHLMONITOR        mon;
        PHLWINDOW         lowest;
        std::vector<Slit> cuts;
        Shift             shift(const Vector2D& pos, double lo = -1e9, double hi = 1e9) const {
            const auto p = (pos - mon->m_position) * mon->m_scale;
            return shiftAt(cuts, p.x, p.y, (lo - mon->m_position.x) * mon->m_scale, (hi - mon->m_position.x) * mon->m_scale);
        }
    };
    static std::optional<Openings> openings(const Vector2D& pos, PHLWORKSPACE ws) {
        Openings o;
        for (auto& slot : gaps) {
            auto gap = slot.get();
            auto m   = gap->mon.lock();
            auto w   = gap->win.lock();
            if (gap->gone || !w || !m || w->m_workspace != ws || !CBox{m->m_position, m->m_size}.containsPoint(pos) || !here(gap, m) || !raised(gap))
                continue;
            o.mon = m;
            if (!o.lowest || beneath(w, o.lowest))
                o.lowest = w;
            o.cuts.push_back(slit(gap, m));
        }
        return o.lowest ? std::optional{o} : std::nullopt;
    }

    static Vector2D original(const Vector2D& pos, PHLWINDOW w) {
        if (gaps.empty() || !w || ours(w))
            return pos;
        const auto o = openings(pos, w->m_workspace);
        if (!o || !beneath(w, o->lowest))
            return pos;
        const auto b = w->getWindowMainSurfaceBox();
        const auto d = o->shift(pos, b.x, b.x + b.w);
        return pos - Vector2D{d.x, d.y} / o->mon->m_scale;
    }

    static PHLWINDOW under(const Vector2D& pos, uint16_t props, PHLWINDOW ignore, PHLWORKSPACE ws, PHLWINDOW lowest) {
        using namespace Desktop::View;
        const auto& windows = Desktop::windowState()->windows();
        const auto  usable  = [&](PHLWINDOW w) {
            return w && w->mapped() && w->m_workspace == ws && w != ignore && !ours(w) && beneath(w, lowest) && w->acceptsInput() && !w->shouldntFocus() &&
                   !w->m_ruleApplicator->noFocus().valueOrDefault();
        };
        const auto popup = [&](PHLWINDOW w) { return !w->backend().isX11() && w->hasPopupAt(pos); };
        if (!(props & (SKIP_FULLSCREEN_PRIORITY | FLOATING_ONLY)))
            if (auto w = Fullscreen::controller()->getFullscreenWindow(ws))
                return w != ignore && (!Fullscreen::controller()->isFullscreen(w, Fullscreen::FSMODE_MAXIMIZED) || w->getWindowBoxUnified(props).containsPoint(pos)) ? w : nullptr;
        for (auto& w : windows | std::views::reverse)
            if (usable(w) && w->isFloating() && (w->getWindowBoxUnified(props).containsPoint(pos) || popup(w)))
                return w;
        if (props & FLOATING_ONLY)
            return nullptr;
        for (auto& w : windows)
            if (usable(w) && !w->isFloating() && popup(w))
                return w;
        for (auto& w : windows)
            if (usable(w) && !w->isFloating() && (props & USE_PROP_TILED ? w->getWindowBoxUnified(props) : w->layoutBox()).containsPoint(pos))
                return w;
        return nullptr;
    }

    static PHLWINDOW onWindowAt(const Desktop::CViewHitTester* self, const Vector2D& pos, uint16_t props, PHLWINDOW ignore, PHLWORKSPACE workspace) {
        auto found = reinterpret_cast<WindowAt>(hookWindow->m_original)(self, pos, props, ignore, workspace);
        if (gaps.empty() || (props & Desktop::View::FOCUS_PRIORITY) || ours(found))
            return found;
        auto ws = workspace ? workspace : found ? found->m_workspace : nullptr;
        for (auto& g : gaps)
            if (auto m = g->mon.lock(); !ws && m && CBox{m->m_position, m->m_size}.containsPoint(pos))
                ws = m->m_activeSpecialWorkspace ? m->m_activeSpecialWorkspace : m->m_activeWorkspace;
        const auto o = openings(pos, ws);
        if (!o || (found && !beneath(found, o->lowest)))
            return found;
        const auto d = o->shift(pos);
        if (d.open || (d.x == 0 && d.y == 0))
            return found;
        return under(pos - Vector2D{d.x, d.y} / o->mon->m_scale, props, ignore, ws, o->lowest);
    }

    static SP<CWLSurfaceResource> onSurfaceAt(const Desktop::CViewHitTester* self, const Vector2D& pos, PHLWINDOW w, Vector2D& local) {
        return reinterpret_cast<SurfaceAt>(hookSurface->m_original)(self, original(pos, w), w, local);
    }

    // the hooks below also run for windows we did not shift, so only correct
    // coordinates that still match the real pointer position
    static Vector2D held(SP<CWLSurfaceResource> surface, const Vector2D& local) {
        auto surf = Desktop::View::CWLSurface::fromResource(surface);
        auto w    = surf ? Desktop::View::CWindow::fromView(surf->view()) : nullptr;
        auto box  = w ? surf->getSurfaceBoxGlobal() : std::nullopt;
        if (!box)
            return local;
        const auto mouse = g_pInputManager->getMouseCoordsInternal();
        const auto raw   = mouse - box->pos();
        if (std::abs(raw.x - local.x) > .5 || std::abs(raw.y - local.y) > .5)
            return local;
        return local + (original(mouse, w) - mouse);
    }
    static void onFocus(CSeatManager* self, SP<CWLSurfaceResource> surface, const Vector2D& local) {
        reinterpret_cast<Focus>(hookFocus->m_original)(self, surface, held(surface, local));
    }
    static void onMotion(CSeatManager* self, uint32_t time, const Vector2D& local) {
        reinterpret_cast<Motion>(hookMotion->m_original)(self, time, held(self->m_state.pointerFocus.lock(), local));
    }

    bool hookInput() {
        const auto add = [](const std::string& name, const std::string& owner, void* to) -> CFunctionHook* {
            for (auto& f : HyprlandAPI::findFunctionsByName(plugin, name))
                if (f.demangled.contains(owner + "::" + name + "("))
                    if (auto h = HyprlandAPI::createFunctionHook(plugin, f.address, to)) {
                        hooks.push_back(h);
                        return h;
                    }
            return nullptr;
        };
        hookWindow  = add("windowAtInternal", "CViewHitTester", (void*)&onWindowAt);
        hookSurface = add("windowSurfaceAt", "CViewHitTester", (void*)&onSurfaceAt);
        hookFocus   = add("setPointerFocus", "CSeatManager", (void*)&onFocus);
        hookMotion  = add("sendPointerMotion", "CSeatManager", (void*)&onMotion);
        return hookWindow && hookSurface && hookFocus && hookMotion && std::ranges::all_of(hooks, [](auto h) { return h->hook(); });
    }
    void unhookInput() {
        for (auto h : hooks)
            HyprlandAPI::removeFunctionHook(plugin, h);
        hooks.clear();
    }

}
