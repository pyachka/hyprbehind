#include "setup.hpp"
#include "drag.hpp"
#include "options.hpp"
#include <algorithm>
#include <format>

namespace Profiles {
    static void program(lua_State* L, int at) {
        const auto name = text(L, at, "class");
        if (name.empty())
            throw std::runtime_error("every program needs a class");
        auto p = std::ranges::find(list, name, &Profile::name);
        if (p == list.end()) {
            list.emplace_back().name = name;
            p                        = list.end() - 1;
        }
        options(L, at, [&](const string& option, int value) {
            return option == "class" || (option == "key" && take(L, value, p->keys)) || (option == "command" && take(L, value, p->command)) ||
                   (option == "position" && take(L, value, p->position)) || (option == "picture" && take(L, value, p->picture)) ||
                   (option == "width" && take(L, value, p->width)) || (option == "height" && take(L, value, p->height)) || (option == "opacity" && take(L, value, p->opacity)) ||
                   (option == "blur" && take(L, value, p->blur)) || (option == "shadow" && take(L, value, p->shadow)) || (option == "diagonal" && take(L, value, p->diagonal)) ||
                   (option == "timeout" && take(L, value, p->timeout));
        });
    }

    static void rule(lua_State* L, Profile& p, int index) {
        const auto   a      = anchors.at(p.position);
        const double height = p.height > 0 ? p.height : a.y == .5 ? 1 : .5;
        if (!(p.width > 0 && p.width <= 1 && height > 0 && height <= 1))
            throw std::runtime_error("width and height must be in (0, 1]: " + p.name);
        if (host(L, "get_active_monitor")) {
            call(L, 0, 1);
            field(L, lua_gettop(L), "reserved");
            const int reserved = lua_gettop(L);
            p.top              = height == 1 || a.y == 0 ? number(L, reserved, "top") : 0;
            p.bottom           = height == 1 || a.y == 1 ? number(L, reserved, "bottom") : 0;
            p.left             = p.width == 1 ? number(L, reserved, "left") : 0;
            p.right            = p.width == 1 ? number(L, reserved, "right") : 0;
        }
        const auto span = [](const char* side, double part, double cut) { return std::format("{}*{:.14g}", side, part) + (cut > 0 ? std::format("-{:.14g}", cut) : ""); };
        const auto edge = [&](const char* side, double part, double cut) { return cut > 0 ? std::format("{:.14g}", cut) : span(side, part, 0); };
        string     pattern;
        for (char c : p.name)
            pattern += string(".^$*+?()[]{}|\\").contains(c) ? string("\\") + c : string(1, c);
        host(L, "window_rule");
        table(L, {{"name", std::format("behind-{}", index)},
                  {"float", true},
                  {"size", span("monitor_w", p.width, p.left + p.right) + " " + span("monitor_h", height, p.top + p.bottom)},
                  {"move", edge("monitor_w", (1 - p.width) * a.x, p.left) + " " + edge("monitor_h", (1 - height) * a.y, p.top)},
                  {"no_anim", true},
                  {"no_wobble", true},
                  {"no_blur", true},
                  {"no_shadow", true},
                  {"border_size", 0.},
                  {"rounding", 0.},
                  {"suppress_event", "maximize fullscreen"}});
        table(L, {{"class", "^" + pattern + "$"}});
        lua_setfield(L, -2, "match");
        call(L, 1, 0);
    }

    static void exportGlobals(lua_State* L) {
        callback(L, [](lua_State* L) {
            auto& p = named(lua_isstring(L, 1) ? lua_tostring(L, 1) : "");
            if (lua_isnoneornil(L, 2))
                toggle(L, p);
            else
                resize(L, p, lua_tonumber(L, 2));
        });
        lua_setglobal(L, "hyprbehind_profile");
    }

    static void listenToWindows(lua_State* L) {
        listen(L, "window.open", [](lua_State* L) {
            const auto w = read(L, 1);
            auto       p = owner(w);
            if (!p || !p->pending)
                return;
            cancel(L, *p);
            show(L, *p, w);
            settle(L, *p, w.address, 3);
        });
        listen(L, "window.close", [](lua_State* L) {
            const auto address = text(L, 1, "address");
            for (auto& p : list)
                if (p.address == address)
                    p.address.clear();
        });
    }

    static void adopt(lua_State* L) {
        const auto all  = windows(L);
        const auto here = workspace(L);
        for (auto& p : list)
            if (auto w = find(p, all); w && w->space == here && door.known(w->address))
                show(L, p, *w);
    }

    void setup(lua_State* L, Door hooks) {
        tasks.clear();
        list.clear();
        drag    = {};
        door    = std::move(hooks);
        speed   = 2.5;
        opacity = .7;
        blur    = 0;
        shadow  = 1;

        double                   width = .3;
        string                   picture, dragKey;
        std::map<string, string> media;
        std::map<string, double> heights  = {{"left", 1},      {"right", 1},      {"top", .35},        {"bottom", .35},
                                             {"top-left", .5}, {"top-right", .5}, {"bottom-left", .5}, {"bottom-right", .5}};
        bool                     programs = false;
        if (!lua_isnoneornil(L, 1)) {
            if (!lua_istable(L, 1))
                throw std::runtime_error("setup expects a table");
            options(L, 1, [&](const string& name, int value) {
                if (name == "programs")
                    return programs = lua_istable(L, value);
                return (name == "width" && take(L, value, width)) || (name == "heights" && take(L, value, heights)) || (name == "media" && take(L, value, media)) ||
                       (name == "picture" && take(L, value, picture)) || (name == "opacity" && take(L, value, opacity)) || (name == "speed" && take(L, value, speed)) ||
                       (name == "blur" && take(L, value, blur)) || (name == "shadow" && take(L, value, shadow)) || (name == "drag" && take(L, value, dragKey));
            });
        }
        if (!(speed > 0))
            throw std::runtime_error("speed must be above 0");
        if (programs) {
            field(L, 1, "programs");
            const int all = lua_gettop(L);
            for (int i = 1, n = lua_rawlen(L, all); i <= n; ++i) {
                lua_rawgeti(L, all, i);
                if (!lua_istable(L, -1))
                    throw std::runtime_error("every program must be a table");
                program(L, lua_gettop(L));
                lua_pop(L, 1);
            }
        }

        for (size_t i = 0; i < list.size(); ++i) {
            auto& p = list[i];
            if (!anchors.contains(p.position))
                throw std::runtime_error("unknown position: " + p.position);
            if (p.width == 0)
                p.width = width;
            if (p.height == 0 && heights.contains(p.position))
                p.height = heights[p.position];
            if (p.picture.empty())
                p.picture = media[p.position].empty() ? picture : media[p.position];
            rule(L, p, i + 1);
            for (auto& key : p.keys)
                shortcut(L, key, [&p](lua_State* L) { toggle(L, p); });
        }

        exportGlobals(L);
        listenToWindows(L);
        if (!dragKey.empty()) {
            shortcut(L, dragKey, dragStart);
            shortcut(L, dragKey, dragEnd, true);
        }

        adopt(L);
    }
}
