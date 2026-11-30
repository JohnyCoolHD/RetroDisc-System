#include "runtime_internal.hpp"

#include <string>


namespace runtime_internal
{


/*
    ================================================================
    RESERVED ENVIRONMENT VARIABLES
    ================================================================

    These variables are owned by RetroDisc.

    In particular, external configuration must never replace the
    canonical Windows profile.
*/

bool isReservedEnvironmentName(
    const std::string& name
)
{
    return
        name == "WINEPREFIX" ||
        name == "STEAM_COMPAT_DATA_PATH" ||
        name == "STEAM_COMPAT_CLIENT_INSTALL_PATH" ||
        name == "STEAM_COMPAT_INSTALL_PATH" ||
        name == "SteamAppId" ||
        name == "SteamGameId" ||
        name == "WINEUSERNAME" ||
        name == "USERNAME" ||
        name == "USERPROFILE" ||
        name == "APPDATA" ||
        name == "LOCALAPPDATA" ||
        name == "WINEDLLOVERRIDES" ||
        name == "WINEESYNC" ||
        name == "WINEFSYNC" ||
        name == "WINE_NTSYNC" ||
        name == "XDG_CONFIG_HOME" ||
        name == "XDG_DATA_HOME" ||
        name == "XDG_CACHE_HOME";
}


} // namespace runtime_internal
