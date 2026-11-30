#include "runtime_internal.hpp"
#include "runtime.hpp"
#include "context.hpp"

#include <string>


using namespace runtime_internal;


/*
    ================================================================
    DESCRIBE LAUNCH COMMAND
    ================================================================

    Builds the shell command launchGame() would execute, without
    running it. Used by --dry-run.
*/

std::string describeLaunchCommand(
    Context& ctx
)
{
    const std::string runtimeUser =
        determineRuntimeUser(ctx);

    if(ctx.runtime == "proton")
    {
        return buildProtonCommand(
            ctx,
            runtimeUser
        );
    }

    return buildWineCommand(
        ctx,
        runtimeUser
    );
}
