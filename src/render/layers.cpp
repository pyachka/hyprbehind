#include "layers.hpp"
#include "state.hpp"
#include <src/desktop/view/LayerSurface.hpp>
#include <src/output/Monitor.hpp>
#include <src/protocols/core/Compositor.hpp>
#include <src/render/Renderer.hpp>

namespace HyprBehind {
    static PHLLS wallpaper(PHLMONITOR m) {
        PHLLS top;
        for (auto& r : m->m_layerSurfaceLayers[0]) {
            auto l = r.lock();
            if (!l || !l->mapped())
                continue;
            top = l;
        }
        return top;
    }

    Render::GL::CGLFramebuffer* frame(SP<Render::IFramebuffer>& fb, int w, int h) {
        if (!fb)
            fb = g_pHyprRenderer->createFB("behind");
        if (!fb->isAllocated() || fb->m_size != Vector2D(w, h))
            fb->alloc(w, h, DRM_FORMAT_ABGR8888);
        return dynamic_cast<Render::GL::CGLFramebuffer*>(fb.get());
    }

    UP<CTexPassElement> sheet(SP<Render::IFramebuffer> fb, const Slit& s) {
        CTexPassElement::SRenderData d;
        d.tex = fb->getTexture();
        d.box = CBox{0, 0, s.w, s.h};
        return makeUnique<CTexPassElement>(std::move(d));
    }

    UP<CTexPassElement> clipped(SP<Render::IFramebuffer> fb, const Slit& s, CBox clip) {
        CTexPassElement::SRenderData d;
        d.tex     = fb->getTexture();
        d.box     = CBox{0, 0, s.w, s.h};
        d.clipBox = clip;
        return makeUnique<CTexPassElement>(std::move(d));
    }

    static bool source(PHLMONITOR m, Slit& s) {
        auto l   = wallpaper(m);
        auto tex = l && l->resource() ? l->resource()->m_current.texture : nullptr;
        auto lb  = l ? l->surfaceLogicalBox() : std::nullopt;
        if (!tex || !tex->m_texID || !lb || tex->m_type == Render::TEXTURE_INVALID || tex->m_type == Render::TEXTURE_3D_LUT)
            return false;
        s.wall = tex->m_texID, s.external = tex->m_type == Render::TEXTURE_EXTERNAL;
        float k = m->m_scale;
        s.lx = (lb->x - m->m_position.x) * k, s.ly = (lb->y - m->m_position.y) * k, s.lw = lb->w * k, s.lh = lb->h * k;
        return true;
    }

    bool backing(Gap* gap, PHLMONITOR m) {
        auto       s = slit(gap, m);
        SavedState keep;
        auto&      picture = *gap->picture;
        auto&      look    = gap->look;
        picture.load(gap);
        Painter::Fill f{(float)gap->box.x, (float)gap->box.y, (float)gap->box.w, (float)gap->box.h, look.solid, look.blur, picture.tex, picture.w, picture.h};
        if (!picture.tex)
            source(m, s);
        auto fb = frame(gap->fill, s.w, s.h);
        return fb && paint.fill(fb->getFBID(), s, f);
    }
}
