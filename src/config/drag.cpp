#include "drag.hpp"
#include <utility>

namespace Profiles {
    void dragStart(lua_State* L) {
        drag = {};
        host(L, "get_monitor_at_cursor");
        call(L, 0, 1);
        const int m = lua_gettop(L);
        host(L, "get_cursor_pos");
        call(L, 0, 1);
        const int c = lua_gettop(L);
        if (lua_isnil(L, m) || lua_isnil(L, c))
            return;
        drag.x         = number(L, c, "x");
        drag.y         = number(L, c, "y");
        const double x = drag.x - number(L, m, "x"), y = drag.y - number(L, m, "y");
        const double scale = number(L, m, "scale", 1);
        drag.dx            = x < 24 ? 1 : x >= number(L, m, "width") / scale - 24 ? -1 : 0;
        drag.dy            = y < 24 ? 1 : y >= number(L, m, "height") / scale - 24 ? -1 : 0;
        for (auto& p : list)
            if (auto a = anchors.at(p.position); (drag.dx || drag.dy) && 1 - 2 * a.x == drag.dx && 1 - 2 * a.y == drag.dy) {
                drag.profile = &p;
                return;
            }
    }

    void dragEnd(lua_State* L) {
        const auto start = std::exchange(drag, {});
        if (!start.profile)
            return;
        host(L, "get_cursor_pos");
        call(L, 0, 1);
        const int c = lua_gettop(L);
        if (!lua_isnil(L, c) && (number(L, c, "x") - start.x) * start.dx + (number(L, c, "y") - start.y) * start.dy >= 80)
            toggle(L, *start.profile);
    }
}
