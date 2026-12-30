#include "decoration.hpp"
#include "layers.hpp"
#include "state.hpp"
#include "../plugin/handle.hpp"
#include <src/desktop/view/window/Window.hpp>
#include <src/output/Monitor.hpp>
#include <src/render/Renderer.hpp>

namespace HyprBehind {
    BottomDecoration::~BottomDecoration() {
        if (auto gap = owner.lock(); gap && gap->under == this)
            gap->under = nullptr;
    }

    void BottomDecoration::draw(Render::CRenderContext& ctx, PHLMONITOR m, float const&, const Render::SWindowRenderPresentation&) {
        auto slot = owner.lock();
        auto gap  = slot.get();
        if (!here(gap, m) || gap->gone || !usable(ctx))
            return;
        party = part(slot, ctx, m);
        if (!party)
            return;
        g_pHyprRenderer->addPassElement(ctx, makeUnique<OpeningPass>(slot, party, OpeningPass::COPY, slit(gap, m), area(gap, m)));
        if (backing(gap, m))
            g_pHyprRenderer->addPassElement(ctx, clipped(gap->fill, slit(gap, m), gap->box));
    }

    TopDecoration::~TopDecoration() {
        if (auto gap = owner.lock(); gap && gap->over == this)
            gap->over = nullptr;
    }

    void TopDecoration::draw(Render::CRenderContext& ctx, PHLMONITOR m, float const&, const Render::SWindowRenderPresentation&) {
        auto slot = owner.lock();
        auto gap  = slot.get();
        if (!here(gap, m) || gap->gone || !usable(ctx) || !gap->under || !gap->under->party)
            return;
        auto s = slit(gap, m);
        {
            SavedState keep;
            if (!frame(gap->cover, s.w, s.h))
                return;
        }
        g_pHyprRenderer->addPassElement(ctx, makeUnique<OpeningPass>(slot, gap->under->party, OpeningPass::COVER, s, area(gap, m)));
        g_pHyprRenderer->addPassElement(ctx, clipped(gap->cover, s, gap->box));
    }

    Slot attach(PHLWINDOW w) {
        for (auto& g : gaps)
            if (!g->gone && g->win.lock() == w)
                return g;
        if (gaps.size() >= 16)
            return {};
        auto slot = std::make_shared<Gap>();
        gaps.push_back(slot);
        auto gap     = slot.get();
        gap->picture = std::make_unique<Picture>();
        gap->win     = w;
        gap->mon     = w->m_monitor;
        gap->last    = Clock::now();
        auto u       = makeShared<BottomDecoration>(w, slot);
        auto o       = makeShared<TopDecoration>(w, slot);
        gap->under = u.get(), gap->over = o.get();
        HyprlandAPI::addWindowDecoration(plugin, w, u);
        HyprlandAPI::addWindowDecoration(plugin, w, o);
        refresh(gap);
        return slot;
    }

    void detach(Gap* gap) {
        if (!gap)
            return;
        for (IHyprWindowDecoration* d : {(IHyprWindowDecoration*)gap->under, (IHyprWindowDecoration*)gap->over})
            if (d)
                HyprlandAPI::removeWindowDecoration(plugin, d);
        gap->under = nullptr, gap->over = nullptr;
    }
}
