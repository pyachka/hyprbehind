#pragma once
#include "pass.hpp"
#include <src/render/decorations/IHyprWindowDecoration.hpp>

namespace HyprBehind {
    class Decoration : public IHyprWindowDecoration {
      public:
        std::weak_ptr<Gap> owner;
        Decoration(PHLWINDOW w, Slot g) : IHyprWindowDecoration(w), owner(g) {}
        SDecorationPositioningInfo getPositioningInfo() override {
            return {};
        }
        void            onPositioningReply(const SDecorationPositioningReply&) override {}
        eDecorationType getDecorationType() override {
            return DECORATION_CUSTOM;
        }
        void     updateWindow(PHLWINDOW) override {}
        void     damageEntire() override {}
        uint64_t getDecorationFlags() override {
            return DECORATION_NON_SOLID;
        }
        std::string getDisplayName() override {
            return "Behind";
        }
    };

    class BottomDecoration : public Decoration {
      public:
        using Decoration::Decoration;
        Party party;
        ~BottomDecoration() override;
        eDecorationLayer getDecorationLayer() override {
            return DECORATION_LAYER_BOTTOM;
        }
        void draw(Render::CRenderContext& ctx, PHLMONITOR m, float const&, const Render::SWindowRenderPresentation&) override;
    };

    class TopDecoration : public Decoration {
      public:
        using Decoration::Decoration;
        ~TopDecoration() override;
        eDecorationLayer getDecorationLayer() override {
            return DECORATION_LAYER_OVERLAY;
        }
        void draw(Render::CRenderContext& ctx, PHLMONITOR m, float const&, const Render::SWindowRenderPresentation&) override;
    };

    Slot attach(PHLWINDOW w);
    void detach(Gap* gap);
}
