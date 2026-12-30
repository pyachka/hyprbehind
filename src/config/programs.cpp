#include "programs.hpp"
#include <cmath>

namespace Profiles {
    static bool matches(const Profile& p, const Window& w) {
        return w.first == p.name || w.name == p.name;
    }

    Profile* owner(const Window& w) {
        for (auto& name : {w.first, w.name})
            for (auto& p : list)
                if (p.name == name)
                    return &p;
        return nullptr;
    }

    const Window* find(const Profile& p, const std::vector<Window>& all) {
        const Window* found = nullptr;
        for (auto& w : all) {
            if (!w.mapped || !matches(p, w))
                continue;
            if (w.address == p.address)
                return &w;
            if (!found)
                found = &w;
        }
        return found;
    }

    Profile& named(const string& name) {
        for (auto& p : list)
            if (p.name == name)
                return p;
        throw std::runtime_error("unknown window class: " + name);
    }

    void cancel(lua_State* L, Profile& p) {
        if (!p.pending)
            return;
        lua_rawgeti(L, LUA_REGISTRYINDEX, p.timer);
        field(L, lua_gettop(L), "set_enabled");
        lua_insert(L, -2);
        lua_pushboolean(L, false);
        call(L, 2, 0);
        luaL_unref(L, LUA_REGISTRYINDEX, p.timer);
        tasks.erase(p.pending);
        p.pending = 0;
        p.timer   = LUA_NOREF;
    }

    void show(lua_State* L, Profile& p, const Window& w) {
        const auto here = workspace(L);
        if (here.empty() || !door.attach(L, w.address))
            return;
        cancel(L, p);
        p.address        = w.address;
        const auto a     = anchors.at(p.position);
        const bool sweep = a.x == .5 || a.y == .5 || p.diagonal;
        door.set(L, w.address,
                 {sweep ? 1 - 2 * a.x : 0, sweep ? 1 - 2 * a.y : 0, speed, p.picture.empty() ? 1 : p.opacity.value_or(opacity), p.blur.value_or(blur), p.shadow.value_or(shadow),
                  p.picture});
        if (w.space != here)
            window(L, "move", {{"workspace", here}, {"window", Slot{w.at}}, {"follow", false}});
        if (p.height > 0)
            door.height(L, w.address, p.height, a.y);
        door.shut(L, w.address, false);
        for (auto& other : windows(L))
            if (auto q = owner(other); q && q != &p && q->address == other.address && other.space == here)
                window(L, "alter_zorder", {{"mode", "top"}, {"window", Slot{other.at}}});
        window(L, "alter_zorder", {{"mode", "top"}, {"window", Slot{w.at}}});
        focus(L, w.at);
    }

    void settle(lua_State* L, Profile& p, const string& address, int tries) {
        after(L, 300, [&p, address, tries](lua_State* L) {
            if (p.address != address)
                return;
            for (auto& w : windows(L)) {
                if (w.address != address)
                    continue;
                const int top = lua_gettop(L);
                if (!field(L, w.at, "monitor") || !field(L, w.at, "size") || !field(L, w.at, "at"))
                    break;
                const auto   a     = anchors.at(p.position);
                const double scale = number(L, top + 1, "scale", 1), mw = number(L, top + 1, "width") / scale, mh = number(L, top + 1, "height") / scale;
                const double part   = p.height > 0 ? p.height : a.y == .5 ? 1 : .5;
                const double width  = std::floor(mw * p.width - p.left - p.right + .5);
                const double height = std::floor(mh * part - p.top - p.bottom + .5);
                if (std::abs(number(L, top + 2, "x") - width) <= 2 && std::abs(number(L, top + 2, "y") - height) <= 2)
                    break;
                const double x = p.left > 0 ? p.left : std::floor((mw - width) * a.x + .5);
                const double y = p.top > 0 ? p.top : std::floor((mh - height) * a.y + .5);
                window(L, "resize", {{"x", width}, {"y", height}, {"relative", false}, {"window", Slot{w.at}}});
                window(L, "move", {{"x", number(L, top + 1, "x") + x}, {"y", number(L, top + 1, "y") + y}, {"relative", false}, {"window", Slot{w.at}}});
                break;
            }
            if (tries > 1)
                settle(L, p, address, tries - 1);
        });
    }

    static void launch(lua_State* L, Profile& p) {
        p.pending = after(L, p.timeout, [&p](lua_State* L) {
            luaL_unref(L, LUA_REGISTRYINDEX, p.timer);
            p.pending = 0;
            p.timer   = LUA_NOREF;
        });
        p.timer   = luaL_ref(L, LUA_REGISTRYINDEX);
        exec(L, p.command);
    }

    static void hide(lua_State* L, Profile& p, const string& address, const string& here) {
        door.shut(L, address, true);
        p.busy = true;
        after(L, std::ceil(650 / speed) + 20, [&p, address, here](lua_State* L) {
            p.busy         = false;
            const auto all = windows(L);
            const auto w   = find(p, all);
            if (!w || w->address != address || p.address != address || w->space != here)
                return;
            window(L, "move", {{"workspace", HIDDEN}, {"window", Slot{w->at}}, {"follow", false}});
        });
    }

    void toggle(lua_State* L, Profile& p) {
        if (p.busy)
            return;
        const auto all = windows(L);
        const auto w   = find(p, all);
        if (!w) {
            if (!p.pending && !p.command.empty())
                launch(L, p);
            return;
        }
        const auto here = workspace(L);
        if (w->address == p.address && w->space == here)
            hide(L, p, w->address, here);
        else
            show(L, p, *w);
    }

    void resize(lua_State* L, Profile& p, double height) {
        if (!(height > 0 && height <= 1))
            throw std::runtime_error("height must be in (0, 1]");
        p.height       = height;
        const auto all = windows(L);
        const auto w   = find(p, all);
        if (!w || w->address != p.address || w->space != workspace(L))
            return;
        if (!door.height(L, w->address, height, anchors.at(p.position).y))
            throw std::runtime_error("cannot resize this window");
    }
}
