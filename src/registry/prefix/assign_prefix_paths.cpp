#include "prefix_internal.hpp"
#include "context.hpp"

#include <filesystem>
#include <string>

#include <unistd.h>


namespace prefix_internal
{


/*
    ================================================================
    ASSIGN PREFIX PATHS
    ================================================================
*/

void assignPrefixPaths(
    Context& ctx
)
{
    const auto persistentGameDirectory =
        ctx.dataPath.empty()
            ? getHome() /
              "Games" /
              "RetroDisc" /
              ctx.gameId
            : ctx.dataPath;


    const auto temporaryPrefixDirectory =
        std::filesystem::path("/tmp") /
        (
            ctx.gameId +
            "-" +
            std::to_string(getpid())
        );


    ctx.prefixLowerDirectory =
        ctx.globalPrefixDirectory;

    ctx.prefixOverlayDirectory =
        persistentGameDirectory /
        "prefix";

    ctx.prefixRuntimeUpperDirectory =
        temporaryPrefixDirectory /
        "prefix_upper";

    ctx.prefixWorkDirectory =
        temporaryPrefixDirectory /
        "prefix_work";

    ctx.prefixMergedDirectory =
        temporaryPrefixDirectory /
        "merged_prefix";

    ctx.prefixMergedPfxDirectory =
        ctx.prefixMergedDirectory /
        "pfx";
}


} // namespace prefix_internal
