#pragma once
#include "geometry.hpp"
#include "spring.hpp"
#include "../render/canvas.hpp"
#include "../render/painter.hpp"
#include "../render/picture.hpp"
#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include <src/desktop/DesktopTypes.hpp>
#include <src/render/Framebuffer.hpp>

namespace HyprBehind {
    using Clock = std::chrono::steady_clock;
    class BottomDecoration;
    class TopDecoration;

    struct Look {
        float       dx = 0, dy = 0;
        float       speed = 2, solid = 1, blur = 0, shade = 1;
        std::string picture;
    };

    struct Gap {
        Look                     look;
        std::unique_ptr<Picture> picture;
        bool                     retired = false;
        PHLWINDOWREF             win;
        PHLMONITORREF            mon;
        BottomDecoration*        under = nullptr;
        TopDecoration*           over  = nullptr;
        Spring                   open;
        bool                     shut   = false;
        bool                     gone   = false;
        bool                     moving = false;
        CBox                     box;
        float                    from = 0, wide = 0, fade = 1;
        Clock::time_point        last;
        SP<Render::IFramebuffer> doors, cover, fill;
        Canvas                   desk, back;
        void*                    space = nullptr;
        void                     drop();
    };
    using Slot = std::shared_ptr<Gap>;

    inline std::vector<Slot> gaps;

    bool here(Gap* gap, PHLMONITOR m);
    bool raised(Gap* gap);
    Slit slit(Gap* gap, PHLMONITOR m);
    void place(Gap* gap, PHLMONITOR m);
    CBox area(Gap* gap, PHLMONITOR m);
    void refresh(Gap* gap);
}
