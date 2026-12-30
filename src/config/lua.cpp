#include "lua.hpp"
#include <cmath>

namespace Profiles {
    void call(lua_State* L, int args, int results) {
        if (lua_pcall(L, args, results, 0) == LUA_OK)
            return;
        const auto  text  = lua_tostring(L, -1);
        std::string error = text ? text : "Lua error";
        lua_pop(L, 1);
        throw std::runtime_error(error);
    }

    bool field(lua_State* L, int from, const char* name) {
        if (!lua_istable(L, from) && !lua_isuserdata(L, from)) {
            lua_pushnil(L);
            return false;
        }
        return lua_getfield(L, from, name) != LUA_TNIL;
    }

    string text(lua_State* L, int from, const char* name) {
        field(L, from, name);
        string result = lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1) : "";
        lua_pop(L, 1);
        return result;
    }

    double number(lua_State* L, int from, const char* name, double fallback) {
        field(L, from, name);
        const double result = lua_isnumber(L, -1) ? lua_tonumber(L, -1) : fallback;
        lua_pop(L, 1);
        return result;
    }

    void push(lua_State* L, const Value& value) {
        if (auto b = std::get_if<bool>(&value))
            lua_pushboolean(L, *b);
        else if (auto s = std::get_if<string>(&value))
            lua_pushlstring(L, s->data(), s->size());
        else if (auto slot = std::get_if<Slot>(&value))
            lua_pushvalue(L, slot->at);
        else if (const double n = std::get<double>(value); n == std::floor(n))
            lua_pushinteger(L, (lua_Integer)n);
        else
            lua_pushnumber(L, n);
    }

    void table(lua_State* L, Fields fields) {
        lua_newtable(L);
        for (auto& [name, value] : fields) {
            push(L, value);
            lua_setfield(L, -2, name);
        }
    }
}
