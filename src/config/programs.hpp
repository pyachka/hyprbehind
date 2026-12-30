#pragma once
#include "compositor.hpp"
#include <functional>
#include <map>
#include <optional>
#include <vector>

namespace Profiles {
    struct Look {
        double dx, dy, speed, opacity, blur, shadow;
        string picture;
    };

    struct Door {
        std::function<bool(lua_State*, const string&)>                 attach;
        std::function<void(lua_State*, const string&, const Look&)>    set;
        std::function<bool(lua_State*, const string&, double, double)> height;
        std::function<void(lua_State*, const string&, bool)>           shut;
        std::function<bool(const string&)>                             known;
    };

    struct Profile {
        string                name, command, position = "center", picture;
        std::vector<string>   keys;
        double                width = 0, height = 0;
        std::optional<double> opacity, blur, shadow;
        bool                  diagonal = true, busy = false;
        double                timeout = 30000;
        double                left = 0, right = 0, top = 0, bottom = 0;
        string                address;
        int                   pending = 0, timer = LUA_NOREF;
    };

    struct Anchor {
        double x, y;
    };

    inline const std::map<string, Anchor> anchors = {
        {"top-left", {0, 0}}, {"top", {.5, 0}},        {"top-right", {1, 0}}, {"left", {0, .5}},        {"center", {.5, .5}},
        {"right", {1, .5}},   {"bottom-left", {0, 1}}, {"bottom", {.5, 1}},   {"bottom-right", {1, 1}},
    };
    constexpr auto HIDDEN = "special:behind";

    inline std::vector<Profile> list;
    inline double               speed = 2.5, opacity = .7, blur = 0, shadow = 1;
    inline Door                 door;

    Profile*      owner(const Window& w);
    const Window* find(const Profile& p, const std::vector<Window>& all);
    Profile&      named(const string& name);
    void          cancel(lua_State* L, Profile& p);
    void          show(lua_State* L, Profile& p, const Window& w);
    void          settle(lua_State* L, Profile& p, const string& address, int tries);
    void          toggle(lua_State* L, Profile& p);
    void          resize(lua_State* L, Profile& p, double height);
}
