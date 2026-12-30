#pragma once
#include "lua.hpp"
#include <functional>
#include <map>
#include <vector>

namespace Profiles {
    using Task = std::function<void(lua_State*)>;

    struct Window {
        int    at     = 0;
        int    pid    = 0;
        bool   mapped = false;
        string address, name, first, space;
    };

    inline std::map<int, Task> tasks;

    bool                host(lua_State* L, const char* name);
    void                focus(lua_State* L, int window);
    void                window(lua_State* L, const char* action, Fields fields);
    void                exec(lua_State* L, const string& command);
    int                 callback(lua_State* L, Task task);
    int                 invoke(lua_State* L);
    int                 after(lua_State* L, double delay, Task task);
    void                listen(lua_State* L, const char* event, Task task);
    void                shortcut(lua_State* L, const string& key, Task task, bool release = false);
    Window              read(lua_State* L, int at);
    std::vector<Window> windows(lua_State* L);
    string              workspace(lua_State* L);
}
