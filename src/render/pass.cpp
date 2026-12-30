#include "pass.hpp"
#include "layers.hpp"
#include "state.hpp"
#include <src/output/Monitor.hpp>
#include <src/render/OpenGL.hpp>
#include <src/render/Renderer.hpp>

namespace HyprBehind {
    std::vector<UP<IPassElement>> OpeningPass::draw(Render::CRenderContext&) {
        auto gap = owner.get();
        if (gap->retired)
            return {};
        const bool  stale = turn != party->turn;
        const float full  = std::max(1.f, gap->wide * .5f);
        const bool  whole = !stale && s.half_ >= full - .5f;
        SavedState  keep;
        if (step == PART && !stale) {
            gap->desk.copy(keep.write, s.w, s.h);
            auto                          fb = frame(gap->doors, s.w, s.h);
            std::vector<UP<IPassElement>> next;
            if (!fb || !paint.doors(fb->getFBID(), gap->desk.tex, s, cuts))
                return next;
            for (auto& g : ghosts)
                if (!g->retired && g->fill)
                    next.emplace_back(clipped(g->fill, s, g->box));
            next.emplace_back(sheet(gap->doors, s));
            return next;
        }
        if (step == COPY && !whole)
            gap->back.copy(keep.write, s.w, s.h);
        if (step == COVER && gap->cover)
            if (auto fb = frame(gap->cover, s.w, s.h)) {
                auto c = s;
                c.shade *= std::clamp((1 - s.half_ / full) * 5, 0.f, 1.f);
                if (stale)
                    c.half_ = -2;
                paint.cover(fb->getFBID(), whole ? 0 : gap->back.tex, c);
            }
        return {};
    }

    Party part(Slot slot, Render::CRenderContext& ctx, PHLMONITOR m) {
        auto  gap   = slot.get();
        Party party = nullptr;
        for (auto& p : parties)
            if (p->mon.lock() == m && p->space == gap->space)
                party = p;
        if (party && std::ranges::find(party->drawn, gap) == party->drawn.end()) {
            party->drawn.push_back(gap);
            return party;
        }
        auto s = slit(gap, m);
        {
            SavedState keep;
            if (!frame(gap->doors, s.w, s.h))
                return nullptr;
        }
        if (!party) {
            party        = std::make_shared<Parting>();
            party->mon   = m;
            party->space = gap->space;
            parties.push_back(party);
        }
        // Hyprland draws floating windows twice when another window is maximized,
        // only the last turn may push the desktop apart
        party->turn++;
        party->drawn = {gap};
        auto work    = makeUnique<OpeningPass>(slot, party, OpeningPass::PART, s, CBox{{}, m->m_size});
        for (auto& g : gaps) {
            if (g->space != gap->space || g->open.at <= 0 || !here(g.get(), m) || !raised(g.get()))
                continue;
            work->cuts.push_back(slit(g.get(), m));
            if (g->gone && backing(g.get(), m))
                work->ghosts.push_back(g);
        }
        g_pHyprRenderer->addPassElement(ctx, std::move(work));
        return party;
    }

    bool usable(Render::CRenderContext& ctx) {
        return ctx.m_mode == Render::RENDER_MODE_NORMAL && !ctx.m_renderingCapture && !ctx.m_renderingSnapshot && !ctx.m_gl.fakeFrame && !paint.failed;
    }
}
