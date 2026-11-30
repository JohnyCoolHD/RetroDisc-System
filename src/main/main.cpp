#include "main_internal.hpp"
#include "context.hpp"
#include "config.hpp"
#include "filesystem.hpp"
#include "runtime.hpp"
#include "registry.hpp"
#include "discord.hpp"
#include "logging.hpp"

#include <exception>
#include <filesystem>
#include <iostream>


using namespace main_internal;


/*
    ================================================================
    MAIN
    ================================================================
*/

int main(
    int argc,
    char* argv[]
)
{
    Context ctx;

    DiscordPresence discord;


    /*
        ============================================================
        VALIDATE ARGUMENTS
        ============================================================
    */

    if(
        argc < 1 ||
        argv == nullptr ||
        argv[0] == nullptr ||
        *argv[0] == '\0'
    )
    {
        std::cerr
            << "Could not determine RetroDisc executable path."
            << std::endl;

        return 1;
    }


    /*
        ============================================================
        COMMAND LINE
        ============================================================
    */

    switch(
        parseCommandLine(
            argc,
            argv,
            ctx
        )
    )
    {
        case ParseResult::Continue:
            break;

        case ParseResult::Exit:
            return 0;

        case ParseResult::Error:
            return 1;
    }


    logging::initialize(
        ctx.options.quiet
            ? logging::Level::Quiet
            : ctx.options.verbose
                ? logging::Level::Verbose
                : logging::Level::Normal
    );


    /*
        ============================================================
        DETERMINE RETRODISC ROOT
        ============================================================
    */

    try
    {
        ctx.root =
            std::filesystem::canonical(
                argv[0]
            ).parent_path();
    }
    catch(const std::exception& e)
    {
        std::cerr
            << "Could not determine executable directory:"
            << std::endl
            << e.what()
            << std::endl;

        try
        {
            ctx.root =
                std::filesystem::current_path();
        }
        catch(...)
        {
            return 1;
        }
    }


    std::cout
        << "RetroDisc Root: "
        << ctx.root
        << std::endl;


    /*
        ============================================================
        DATA PATH
        ============================================================
    */

    if(!ctx.dataPath.empty())
    {
        std::cout
            << "Custom DataPath:"
            << std::endl
            << "    "
            << ctx.dataPath
            << std::endl;
    }
    else
    {
        std::cout
            << "DataPath:"
            << std::endl
            << "    Default"
            << std::endl;
    }


    /*
        ============================================================
        GAMEDATA
        ============================================================
    */

    if(
        !std::filesystem::is_directory(
            ctx.root /
            "gamedata"
        )
    )
    {
        std::cerr
            << "GameData directory was not found:"
            << std::endl
            << "    "
            << ctx.root /
               "gamedata"
            << std::endl;

        return 1;
    }


    /*
        ============================================================
        MANIFEST
        ============================================================
    */

    if(
        !loadManifest(
            ctx
        )
    )
    {
        std::cerr
            << "Failed to load manifest."
            << std::endl;

        return 1;
    }


    /*
        ============================================================
        PROCESS NAME
        ============================================================
    */

    setProcessName(
        ctx.gameName
    );


    /*
        ============================================================
        CONFIG
        ============================================================
    */

    if(
        !loadConfig(
            ctx
        )
    )
    {
        std::cerr
            << "Failed to load config."
            << std::endl;

        return 1;
    }


    /*
        ============================================================
        COMMAND LINE OVERRIDES
        ============================================================

        command line  >  config.json  >  manifest.json
    */

    if(
        !applyCommandLineOptions(
            ctx
        )
    )
    {
        return 1;
    }


    /*
        ============================================================
        RUNTIME
        ============================================================

        Resolved before anything is mounted or created, so a wrong
        --runtime-path / --runtime-version fails early.
    */

    if(
        !resolveRuntime(
            ctx
        )
    )
    {
        return 1;
    }


    /*
        ============================================================
        DRY RUN
        ============================================================
    */

    if(ctx.options.dryRun)
    {
        return runDryRun(
            ctx
        )
            ? 0
            : 1;
    }


    /*
        ============================================================
        GAME FILESYSTEM
        ============================================================
    */

    if(
        !prepareFilesystem(
            ctx
        )
    )
    {
        std::cerr
            << "Filesystem preparation failed."
            << std::endl;

        cleanup(
            ctx
        );

        return 1;
    }


    /*
        ============================================================
        WINE PREFIX
        ============================================================
    */

    if(
        !preparePrefix(
            ctx
        )
    )
    {
        std::cerr
            << "Prefix preparation failed."
            << std::endl;

        cleanup(
            ctx
        );

        return 1;
    }


    /*
        ============================================================
        DISCORD RICH PRESENCE
        ============================================================
    */

    if(ctx.options.noDiscord)
    {
        std::cout
            << "Discord Rich Presence disabled."
            << std::endl;
    }
    else if(
        discord.connect(
            DISCORD_APPLICATION_ID
        )
    )
    {
        /*
            Discord failure must never prevent the game from
            launching.
        */

        if(
            !discord.setActivity(
                ctx.gameName,
                ctx.gameId
            )
        )
        {
            discord.disconnect();
        }
    }


    /*
        ============================================================
        LAUNCH
        ============================================================
    */

    if(
        !launchGame(
            ctx
        )
    )
    {
        std::cerr
            << "Game launch failed."
            << std::endl;

        discord.clearActivity();
        discord.disconnect();

        cleanup(
            ctx
        );

        return 1;
    }


    /*
        ============================================================
        DISCORD CLEANUP
        ============================================================
    */

    discord.clearActivity();
    discord.disconnect();


    /*
        ============================================================
        FINAL CLEANUP
        ============================================================
    */

    if(
        !cleanup(
            ctx
        )
    )
    {
        return 1;
    }


    return 0;
}
