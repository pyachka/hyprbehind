#pragma once
#include "gap.hpp"
#include "../config/programs.hpp"
#include <string_view>

namespace HyprBehind {
    PHLWINDOW   lookup(std::string_view address);
    bool        ours(PHLWINDOW w);
    bool        setHeight(PHLWINDOW w, double fraction, double anchor);
    void        setShut(PHLWINDOW w, bool shut);
    void        setLook(PHLWINDOW w, const Profiles::Look& from);
    std::string status();
}
