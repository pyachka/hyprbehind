#pragma once
#include "../gap/gap.hpp"
#include <src/render/Context.hpp>
#include <src/render/pass/PassElement.hpp>

namespace HyprBehind {
    struct Parting {
        PHLMONITORREF     mon;
        void*             space = nullptr;
        uint64_t          turn  = 0;
        std::vector<Gap*> drawn;
    };
    using Party = std::shared_ptr<Parting>;

    inline std::vector<Party> parties;

    struct OpeningPass : IPassElement {
        enum Step { PART, COPY, COVER };
        Slot              owner;
        Party             party;
        Step              step;
        Slit              s;
        CBox              area;
        uint64_t          turn;
        std::vector<Slit> cuts;
        std::vector<Slot> ghosts;
        OpeningPass(Slot g, Party p, Step k, Slit v, CBox a) : owner(g), party(p), step(k), s(v), area(a), turn(p->turn) {}
        bool needsLiveBlur(Render::CRenderContext&) override {
            return step != COVER;
        }
        std::optional<CBox> boundingBox(Render::CRenderContext&) override {
            return area;
        }
        bool needsPrecomputeBlur(Render::CRenderContext&) override {
            return false;
        }
        const char* passName() override {
            return "HyprBehind";
        }
        ePassElementType type() override {
            return EK_CUSTOM;
        }
        bool undiscardable(Render::CRenderContext&) override {
            return true;
        }
        bool disableSimplification(Render::CRenderContext&) override {
            return true;
        }
        std::vector<UP<IPassElement>> draw(Render::CRenderContext&) override;
    };

    Party part(Slot slot, Render::CRenderContext& ctx, PHLMONITOR m);
    bool  usable(Render::CRenderContext& ctx);
}
