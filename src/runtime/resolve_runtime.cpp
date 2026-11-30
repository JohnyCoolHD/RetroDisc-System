#include "runtime_internal.hpp"
#include "runtime.hpp"
#include "context.hpp"
#include "logging.hpp"

#include <filesystem>
#include <iostream>
#include <system_error>


using namespace runtime_internal;


namespace
{


bool validProtonPath(
    const std::filesystem::path& path
)
{
    std::error_code ec;

    if(std::filesystem::is_regular_file(
        path,
        ec
    ))
    {
        return true;
    }

    return
        std::filesystem::is_regular_file(
            path / "proton",
            ec
        );
}


} // namespace


/*
    ================================================================
    RESOLVE RUNTIME
    ================================================================

    Finds the selected Wine or Proton before anything is mounted or
    created, so a wrong --runtime-path / --runtime-version fails
    early.
*/

bool resolveRuntime(
    Context& ctx
)
{
    if(ctx.runtime != "proton")
    {
        if(!resolveWine(ctx))
        {
            return false;
        }

        if(!ctx.resolvedWinePath.empty())
        {
            logging::verbose()
                << "Wine binary:"
                << std::endl
                << "    "
                << ctx.resolvedWinePath
                << std::endl;
        }

        return true;
    }


    /*
        A path given on the command line must be valid. It must
        not silently fall back to a version search.
    */

    if(
        !ctx.options.runtimePath.empty() &&
        !validProtonPath(
            ctx.protonPath
        )
    )
    {
        std::cerr
            << "Proton runtime path is invalid:"
            << std::endl
            << "    "
            << ctx.protonPath
            << std::endl
            << "Expected the proton script or a directory"
            << " containing it."
            << std::endl;

        return false;
    }

    const auto proton =
        resolveProton(ctx);

    if(proton.empty())
    {
        std::cerr
            << "Could not find Proton."
            << std::endl
            << "Use --runtime-path, --runtime-version or set"
            << " proton.version in config.json."
            << std::endl;

        return false;
    }

    std::error_code ec;

    const auto canonical =
        std::filesystem::weakly_canonical(
            proton,
            ec
        );

    ctx.resolvedProtonPath =
        ec
            ? proton
            : canonical;

    logging::verbose()
        << "Proton:"
        << std::endl
        << "    "
        << ctx.resolvedProtonPath
        << std::endl;

    return true;
}
