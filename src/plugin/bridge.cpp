#include "bridge.hpp"
#include "../config/setup.hpp"
#include "../gap/actions.hpp"
#include "../render/decoration.hpp"

namespace HyprBehind {
    int luaSetup(lua_State* L) {
        return Profiles::guard(L, [&] {
            Profiles::setup(L, {.attach =
                                    [](lua_State*, const std::string& address) {
                                        auto w = lookup(address);
                                        return w && attach(w);
                                    },
                                .set    = [](lua_State*, const std::string& address, const Profiles::Look& look) { setLook(lookup(address), look); },
                                .height = [](lua_State*, const std::string& address, double height, double anchor) { return setHeight(lookup(address), height, anchor); },
                                .shut   = [](lua_State*, const std::string& address, bool shut) { setShut(lookup(address), shut); },
                                .known  = [](const std::string& address) { return ours(lookup(address)); }});
        });
    }
}
