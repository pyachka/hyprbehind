#pragma once
#include "gap.hpp"
#include <src/event/EventBus.hpp>

namespace HyprBehind {
    void animate(Gap* gap, PHLMONITOR m);
    void drawClosing(const Event::SRenderStageEvent& e);
}
