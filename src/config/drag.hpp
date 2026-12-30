#pragma once
#include "programs.hpp"

namespace Profiles {
    struct Drag {
        double   x = 0, y = 0;
        int      dx = 0, dy = 0;
        Profile* profile = nullptr;
    };
    inline Drag drag;

    void dragStart(lua_State* L);
    void dragEnd(lua_State* L);
}
