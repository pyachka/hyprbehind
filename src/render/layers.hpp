#pragma once
#include "../gap/gap.hpp"
#include <src/render/gl/GLFramebuffer.hpp>
#include <src/render/pass/TexPassElement.hpp>

namespace HyprBehind {
    Render::GL::CGLFramebuffer* frame(SP<Render::IFramebuffer>& fb, int w, int h);
    UP<CTexPassElement>         sheet(SP<Render::IFramebuffer> fb, const Slit& s);
    UP<CTexPassElement>         clipped(SP<Render::IFramebuffer> fb, const Slit& s, CBox clip);
    bool                        backing(Gap* gap, PHLMONITOR m);
}
