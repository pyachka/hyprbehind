#include "config/compositor.hpp"
#include "gap/actions.hpp"
#include "input/pointer.hpp"
#include "plugin/bridge.hpp"
#include "plugin/events.hpp"
#include "plugin/handle.hpp"
#include <src/ipc/s1/S1.hpp>
#include <stdexcept>

using namespace HyprBehind;

static SP<IPC::Socket1::SCommand> command;

// Do NOT change this function.
APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}
APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE h) {
    plugin = h;
    if (std::string{__hyprland_api_get_hash()} != __hyprland_api_get_client_hash())
        throw std::runtime_error("HyprBehind was built for another Hyprland version, rebuild it with make -B");
    HyprlandAPI::addLuaFunction(h, "behind", "call", Profiles::invoke);
    HyprlandAPI::addLuaFunction(h, "behind", "setup", luaSetup);
    command =
        HyprlandAPI::registerHyprCtlCommand(h, {"behind", IPC::Socket1::COMMAND_MATCH_EXACT, [](const IPC::Socket1::SRequest&) { return IPC::Socket1::SResponse(status()); }});
    connectEvents();
    if (!hookInput()) {
        unhookInput();
        HyprlandAPI::addNotification(h, "HyprBehind: clicks on shifted windows are not remapped", CHyprColor{1.0, 0.6, 0.2, 1.0}, 8000);
    }
    return {"HyprBehind", "Hide windows behind your wallpaper and slide it apart to show them", "pyachka", "0.1.0"};
}
APICALL EXPORT void PLUGIN_EXIT() {
    unhookInput();
    disconnectEvents();
    if (command)
        HyprlandAPI::unregisterHyprCtlCommand(plugin, command);
    command.reset();
    releaseGaps();
}
