#include "prefix_internal.hpp"
#include "registry.hpp"
#include "context.hpp"

#include <string>


using namespace prefix_internal;


/*
    ================================================================
    PLAN PREFIX (--dry-run)
    ================================================================

    Resolves the runtime's base prefix and computes all prefix paths
    without creating, initializing or mounting anything.
*/

bool planPrefix(
    Context& ctx
)
{
    if(ctx.customPrefix)
    {
        return assignCustomPrefixPaths(
            ctx
        );
    }

    std::string versionIdentifier;

    if(!resolveGlobalPrefix(
        ctx,
        versionIdentifier
    ))
    {
        return false;
    }

    assignPrefixPaths(
        ctx
    );

    return true;
}
