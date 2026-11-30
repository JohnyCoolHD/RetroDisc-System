#include "prefix_internal.hpp"
#include "../registry_internal.hpp"
#include "context.hpp"
#include "../../filesystem/filesystem_internal.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>


namespace prefix_internal
{


/*
    ================================================================
    CUSTOM PREFIX (--prefix)
    ================================================================

    The directory is used directly:

        Wine:    WINEPREFIX = <dir>
        Proton:  STEAM_COMPAT_DATA_PATH = <dir>
                 WINEPREFIX = <dir>/pfx

    No overlay is mounted and nothing is written to <datapath>/prefix.
    The prefix belongs to the user.
*/

bool assignCustomPrefixPaths(
    Context& ctx
)
{
    const auto& prefix =
        ctx.options.prefix;

    if(prefix.empty())
    {
        std::cerr
            << "Custom prefix path is empty."
            << std::endl;

        return false;
    }

    const bool useProton =
        (ctx.runtime == "proton");

    std::error_code ec;

    if(
        std::filesystem::exists(
            prefix,
            ec
        ) &&
        !std::filesystem::is_directory(
            prefix,
            ec
        )
    )
    {
        std::cerr
            << "Custom prefix is not a directory:"
            << std::endl
            << "    "
            << prefix
            << std::endl;

        return false;
    }

    /*
        A plain Wine prefix cannot be used by Proton: Proton
        expects a compat-data directory that contains pfx/.
    */

    if(
        useProton &&
        std::filesystem::is_directory(
            prefix / "drive_c",
            ec
        ) &&
        !std::filesystem::is_directory(
            prefix / "pfx",
            ec
        )
    )
    {
        std::cerr
            << "This looks like a plain Wine prefix:"
            << std::endl
            << "    "
            << prefix
            << std::endl
            << "Proton needs a compat-data directory that contains"
            << " pfx/. Use an empty directory"
            << std::endl
            << "(Proton initializes it) or a Proton compat-data"
            << " directory."
            << std::endl;

        return false;
    }

    ctx.prefixMergedDirectory =
        prefix;

    ctx.prefixMergedPfxDirectory =
        useProton
            ? prefix / "pfx"
            : prefix;

    return true;
}


namespace
{


bool winePrefixInitialized(
    const std::filesystem::path& prefix
)
{
    std::error_code ec;

    return
        std::filesystem::is_directory(
            prefix / "drive_c",
            ec
        ) &&
        std::filesystem::is_regular_file(
            prefix / "system.reg",
            ec
        ) &&
        std::filesystem::is_regular_file(
            prefix / "user.reg",
            ec
        );
}


} // namespace


bool prepareCustomPrefix(
    Context& ctx
)
{
    if(!assignCustomPrefixPaths(ctx))
    {
        return false;
    }

    std::error_code ec;

    std::filesystem::create_directories(
        ctx.prefixMergedDirectory,
        ec
    );

    if(ec)
    {
        std::cerr
            << "Could not create custom prefix directory:"
            << std::endl
            << "    "
            << ctx.prefixMergedDirectory
            << std::endl
            << "    "
            << ec.message()
            << std::endl;

        return false;
    }

    std::cout
        << "Using custom prefix (no overlay):"
        << std::endl
        << "    "
        << ctx.prefixMergedDirectory
        << std::endl;

    if(ctx.runtime == "proton")
    {
        /*
            Proton creates pfx/ itself on the first launch.
        */

        if(ctx.resolvedProtonPath.empty())
        {
            std::cerr
                << "Proton was not resolved."
                << std::endl;

            return false;
        }

        return true;
    }

    if(winePrefixInitialized(
        ctx.prefixMergedDirectory
    ))
    {
        return true;
    }

    std::cout
        << "Initializing custom Wine prefix..."
        << std::endl;

    const std::string prefix =
        shellQuote(
            ctx.prefixMergedDirectory.string()
        );

    if(!runCommand(
        "WINEPREFIX=" + prefix +
        " WINEUSERNAME='RetroDisc' wineboot",
        true
    ))
    {
        std::cerr
            << "Could not initialize the custom Wine prefix."
            << std::endl;

        return false;
    }

    if(!runCommand(
        "WINEPREFIX=" + prefix + " wineserver -w",
        true
    ))
    {
        std::cerr
            << "Could not wait for Wine server after prefix"
            << " initialization."
            << std::endl;

        return false;
    }

    if(!winePrefixInitialized(
        ctx.prefixMergedDirectory
    ))
    {
        std::cerr
            << "Wineboot completed, but the custom prefix is"
            << " incomplete:"
            << std::endl
            << "    "
            << ctx.prefixMergedDirectory
            << std::endl;

        return false;
    }

    return true;
}


} // namespace prefix_internal
