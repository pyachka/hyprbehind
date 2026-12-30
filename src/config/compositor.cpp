#include "compositor.hpp"

namespace Profiles {
    static int lastTask = 0;

    bool host(lua_State* L, const char* name) {
        lua_getglobal(L, "hl");
        const bool found = field(L, lua_gettop(L), name);
        lua_remove(L, -2);
        return found;
    }

    void focus(lua_State* L, int window) {
        host(L, "dispatch");
        host(L, "dsp");
        field(L, lua_gettop(L), "focus");
        lua_remove(L, -2);
        table(L, {{"window", Slot{window}}});
        call(L, 1, 1);
        call(L, 1, 0);
    }

    void window(lua_State* L, const char* action, Fields fields) {
        host(L, "dispatch");
        host(L, "dsp");
        field(L, lua_gettop(L), "window");
        field(L, lua_gettop(L), action);
        lua_replace(L, -3);
        lua_pop(L, 1);
        table(L, fields);
        call(L, 1, 1);
        call(L, 1, 0);
    }

    void exec(lua_State* L, const string& command) {
        host(L, "exec_cmd");
        push(L, command);
        call(L, 1, 0);
    }

    // Lua only gets a task number and never a pointer into the plugin,
    // otherwise closing the old Lua state after unload would jump into freed code
    int callback(lua_State* L, Task task) {
        const int id = ++lastTask;
        tasks[id]    = std::move(task);
        luaL_loadstring(L, "local id = ... return function(...) local b = hl.plugin.behind if b then return b.call(id, ...) end end");
        lua_pushinteger(L, id);
        call(L, 1, 1);
        return id;
    }

    int invoke(lua_State* L) {
        const int id = luaL_checkinteger(L, 1);
        lua_remove(L, 1);
        return guard(L, [&] {
            if (auto found = tasks.find(id); found != tasks.end()) {
                auto task = found->second;
                task(L);
            }
        });
    }

    int after(lua_State* L, double delay, Task task) {
        host(L, "timer");
        const int id = callback(L, [task = std::move(task), self = lastTask + 1](lua_State* L) {
            tasks.erase(self);
            task(L);
        });
        table(L, {{"timeout", delay}, {"type", "oneshot"}});
        call(L, 2, 1);
        return id;
    }

    void listen(lua_State* L, const char* event, Task task) {
        host(L, "on");
        lua_pushstring(L, event);
        callback(L, std::move(task));
        call(L, 2, 0);
    }

    void shortcut(lua_State* L, const string& key, Task task, bool release) {
        host(L, "bind");
        push(L, key);
        callback(L, std::move(task));
        if (release)
            table(L, {{"release", true}});
        call(L, release ? 3 : 2, 0);
    }

    Window read(lua_State* L, int at) {
        Window w;
        w.at      = at;
        w.pid     = number(L, at, "pid");
        w.address = text(L, at, "address");
        w.name    = text(L, at, "class");
        w.first   = text(L, at, "initial_class");
        field(L, at, "mapped");
        w.mapped = lua_toboolean(L, -1);
        lua_pop(L, 1);
        field(L, at, "workspace");
        w.space = text(L, lua_gettop(L), "name");
        lua_pop(L, 1);
        return w;
    }

    std::vector<Window> windows(lua_State* L) {
        host(L, "get_windows");
        call(L, 0, 1);
        const int           all = lua_gettop(L), count = lua_rawlen(L, all);
        std::vector<Window> result;
        if (!lua_checkstack(L, count + 20))
            throw std::runtime_error("too many windows");
        for (int i = 1; i <= count; ++i) {
            lua_rawgeti(L, all, i);
            result.push_back(read(L, lua_gettop(L)));
        }
        return result;
    }

    string workspace(lua_State* L) {
        host(L, "get_active_workspace");
        call(L, 0, 1);
        const auto name = text(L, lua_gettop(L), "name");
        lua_pop(L, 1);
        return name;
    }
}
