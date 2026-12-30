#pragma once
#include "programs.hpp"
#include <type_traits>

namespace Profiles {
    template <class Read> void options(lua_State* L, int from, Read read) {
        lua_pushnil(L);
        while (lua_next(L, from)) {
            if (lua_type(L, -2) != LUA_TSTRING)
                throw std::runtime_error("option names must be strings");
            const string name = lua_tostring(L, -2);
            if (!read(name, lua_gettop(L)))
                throw std::runtime_error("unknown or invalid option \"" + name + "\"");
            lua_pop(L, 1);
        }
    }
    inline bool take(lua_State* L, int at, string& value) {
        if (lua_type(L, at) != LUA_TSTRING)
            return false;
        value = lua_tostring(L, at);
        return true;
    }
    template <class Number>
    bool take(lua_State* L, int at, Number& value)
        requires std::is_assignable_v<Number&, double>
    {
        if (lua_type(L, at) != LUA_TNUMBER)
            return false;
        value = lua_tonumber(L, at);
        return true;
    }
    inline bool take(lua_State* L, int at, bool& value) {
        if (!lua_isboolean(L, at))
            return false;
        value = lua_toboolean(L, at);
        return true;
    }
    inline bool take(lua_State* L, int at, std::vector<string>& value) {
        value.assign(1, "");
        if (!lua_istable(L, at))
            return take(L, at, value[0]);
        value.clear();
        for (int i = 1, n = lua_rawlen(L, at); i <= n; ++i) {
            lua_rawgeti(L, at, i);
            const bool ok = take(L, lua_gettop(L), value.emplace_back());
            lua_pop(L, 1);
            if (!ok)
                return false;
        }
        return true;
    }
    template <class T> bool take(lua_State* L, int at, std::map<string, T>& value) {
        if (!lua_istable(L, at))
            return false;
        options(L, at, [&](const string& name, int item) { return anchors.contains(name) && take(L, item, value[name]); });
        return true;
    }

}
