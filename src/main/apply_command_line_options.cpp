#include "main_internal.hpp"
#include "context.hpp"
#include "logging.hpp"

#include <cstdlib>
#include <iostream>
#include <string>


namespace main_internal
{


/*
    ================================================================
    APPLY COMMAND LINE OPTIONS
    ================================================================
*/

bool applyCommandLineOptions(
    Context& ctx
)
{
    const CommandLineOptions& options =
        ctx.options;


    /*
        ============================================================
        RUNTIME
        ============================================================
    */

    if(!options.runtime.empty())
    {
        if(ctx.runtime != options.runtime)
        {
            std::cout
                << "Runtime overridden by command line: "
                << ctx.runtime
                << " -> "
                << options.runtime
                << std::endl;
        }

        ctx.runtime =
            options.runtime;

        /*
            Switching to Proton from a config that was written for
            Wine: there is no Proton section, so fall back to the
            default build instead of failing.
        */

        if(
            ctx.runtime == "proton" &&
            ctx.protonVersion.empty() &&
            ctx.protonPath.empty() &&
            options.runtimeVersion.empty() &&
            options.runtimePath.empty()
        )
        {
            ctx.protonVersion =
                DEFAULT_PROTON_VERSION;
        }
    }

    const bool useProton =
        (ctx.runtime == "proton");


    /*
        ============================================================
        RUNTIME PATH AND VERSION
        ============================================================

        An explicit path wins over a version. A version given on
        the command line replaces a path from config.json.
    */

    if(!options.runtimePath.empty())
    {
        (
            useProton
                ? ctx.protonPath
                : ctx.winePath
        ) = options.runtimePath;
    }

    if(!options.runtimeVersion.empty())
    {
        if(useProton)
        {
            ctx.protonVersion =
                options.runtimeVersion;
        }
        else
        {
            ctx.wineVersion =
                options.runtimeVersion;
        }

        if(options.runtimePath.empty())
        {
            (
                useProton
                    ? ctx.protonPath
                    : ctx.winePath
            ).clear();
        }
        else
        {
            std::cerr
                << "Warning: --runtime-path takes priority over"
                << " --runtime-version."
                << std::endl;
        }
    }


    /*
        ============================================================
        PREFIX
        ============================================================
    */

    ctx.customPrefix =
        !options.prefix.empty();


    /*
        ============================================================
        GAME ARGUMENTS
        ============================================================
    */

    ctx.arguments.insert(
        ctx.arguments.end(),
        options.arguments.begin(),
        options.arguments.end()
    );


    /*
        ============================================================
        ENVIRONMENT
        ============================================================
    */

    for(const auto& [key, value] :
        options.environment)
    {
        ctx.environment[key] =
            value;
    }


    /*
        --quiet also silences Wine's own debug output, unless the
        user chose a WINEDEBUG value explicitly.
    */

    if(
        options.quiet &&
        ctx.environment.find("WINEDEBUG") ==
            ctx.environment.end() &&
        std::getenv("WINEDEBUG") == nullptr
    )
    {
        ctx.environment["WINEDEBUG"] =
            "-all";
    }


    /*
        ============================================================
        VERBOSE SUMMARY
        ============================================================
    */

    auto& log =
        logging::verbose();

    log
        << "Command line overrides applied:"
        << std::endl;

    log
        << "    runtime:         "
        << ctx.runtime
        << std::endl;

    if(!options.runtimePath.empty())
    {
        log
            << "    runtime path:    "
            << options.runtimePath
            << std::endl;
    }

    if(!options.runtimeVersion.empty())
    {
        log
            << "    runtime version: "
            << options.runtimeVersion
            << std::endl;
    }

    if(ctx.customPrefix)
    {
        log
            << "    prefix:          "
            << options.prefix
            << std::endl;
    }

    for(const auto& argument : options.arguments)
    {
        log
            << "    game argument:   "
            << argument
            << std::endl;
    }

    for(const auto& [key, value] :
        options.environment)
    {
        log
            << "    environment:     "
            << key
            << "="
            << value
            << std::endl;
    }

    log
        << "    discord:         "
        << (
            options.noDiscord
                ? "disabled"
                : "enabled"
        )
        << std::endl;

    return true;
}


} // namespace main_internal
