#pragma once
#include <initializer_list>
#include <lua.hpp>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace Profiles {
    using std::string;

    struct Slot {
        int at;
    };
    using Value  = std::variant<bool, double, string, Slot>;
    using Fields = std::initializer_list<std::pair<const char*, Value>>;

    void   call(lua_State* L, int args, int results);
    bool   field(lua_State* L, int from, const char* name);
    string text(lua_State* L, int from, const char* name);
    double number(lua_State* L, int from, const char* name, double fallback = 0);
    void   push(lua_State* L, const Value& value);
    void   table(lua_State* L, Fields fields);

    // lua_error skips C++ destructors, so nothing that owns memory may be alive when it is called
    template <class Body> int guard(lua_State* L, Body body) {
        bool failed = false;
        try {
            body();
        } catch (const std::exception& e) {
            lua_pushstring(L, e.what());
            failed = true;
        }
        return failed ? lua_error(L) : 0;
    }
}
