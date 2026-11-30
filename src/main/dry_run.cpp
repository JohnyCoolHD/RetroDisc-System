#include "main_internal.hpp"
#include "context.hpp"
#include "filesystem.hpp"
#include "registry.hpp"
#include "runtime.hpp"
#include "logging.hpp"

#include "../runtime/runtime_internal.hpp"

#include <filesystem>
#include <string>
#include <system_error>
#include <vector>


namespace main_internal
{


namespace
{


const char* yesNo(
    bool value
)
{
    return value
        ? "yes"
        : "no";
}


const char* enabled(
    bool value
)
{
    return value
        ? "enabled"
        : "disabled";
}


} // namespace


/*
    ================================================================
    DRY RUN
    ================================================================
*/

bool runDryRun(
    Context& ctx
)
{
    std::ostream& out =
        logging::output();

    std::vector<std::string> problems;

    std::error_code ec;


    /*
        ============================================================
        PLAN
        ============================================================

        Only paths are computed. Nothing is created, mounted,
        initialized or started.
    */

    const bool filesystemPlanned =
        planFilesystem(ctx);

    if(!filesystemPlanned)
    {
        problems.push_back(
            "The game filesystem could not be planned."
        );
    }
    else
    {
        const auto executable =
            ctx.gameDirectory /
            ctx.executable;

        const auto status =
            std::filesystem::symlink_status(
                executable,
                ec
            );

        if(
            ec ||
            !(
                std::filesystem::is_regular_file(status) ||
                std::filesystem::is_symlink(status)
            )
        )
        {
            problems.push_back(
                "Executable not found: " +
                executable.string()
            );
        }
    }

    const bool prefixPlanned =
        planPrefix(ctx);

    if(!prefixPlanned)
    {
        problems.push_back(
            "The prefix could not be planned."
        );
    }

    std::string command;

    if(
        filesystemPlanned &&
        prefixPlanned
    )
    {
        command =
            describeLaunchCommand(ctx);

        if(command.empty())
        {
            problems.push_back(
                "The launch command could not be built."
            );
        }
    }


    /*
        ============================================================
        REPORT
        ============================================================
    */

    const std::string line(
        64,
        '='
    );

    out
        << line << "\n"
        << "RETRODISC DRY RUN - the game is NOT started\n"
        << line << "\n"
        << "\n";

    out
        << "Game:\n"
        << "    " << ctx.gameName
        << " (" << ctx.gameId << ")\n"
        << "Executable:\n"
        << "    " << ctx.executable << "\n"
        << "RetroDisc root:\n"
        << "    " << ctx.root << "\n";

    out
        << "Persistent data:\n"
        << "    "
        << (
            filesystemPlanned
                ? ctx.gameOverlayUpperDirectory.parent_path()
                : ctx.dataPath
        )
        << (
            ctx.dataPath.empty()
                ? " (default)"
                : " (--datapath)"
        )
        << "\n";

    out
        << "Config:\n"
        << "    " << ctx.configPath
        << (
            ctx.configFromDefaults
                ? " (does not exist yet; it would be created"
                  " from the defaults on a real start)"
                : ""
        )
        << "\n\n";

    out
        << "Runtime:\n"
        << "    " << ctx.runtime << "\n";

    if(ctx.runtime == "proton")
    {
        out
            << "    version: "
            << (
                ctx.protonVersion.empty()
                    ? "(from path)"
                    : ctx.protonVersion
            )
            << "\n"
            << "    path:    "
            << ctx.resolvedProtonPath
            << "\n";
    }
    else
    {
        out
            << "    version: "
            << (
                ctx.wineVersion.empty()
                    ? "(wine from PATH)"
                    : ctx.wineVersion
            )
            << "\n"
            << "    path:    "
            << (
                ctx.resolvedWinePath.empty()
                    ? std::string("(wine from PATH)")
                    : ctx.resolvedWinePath.string()
            )
            << "\n";
    }

    out
        << "\n"
        << "Prefix:\n";

    if(ctx.customPrefix)
    {
        out
            << "    mode:    custom (used directly, no overlay)\n"
            << "    path:    "
            << ctx.options.prefix
            << "\n"
            << "    exists:  "
            << yesNo(
                std::filesystem::exists(
                    ctx.options.prefix,
                    ec
                )
            )
            << "\n";
    }
    else if(prefixPlanned)
    {
        out
            << "    mode:    overlay\n"
            << "    base:    "
            << ctx.globalPrefixDirectory
            << (
                std::filesystem::exists(
                    ctx.globalPrefixDirectory,
                    ec
                )
                    ? ""
                    : " (would be initialized)"
            )
            << "\n"
            << "    changes: "
            << ctx.prefixOverlayDirectory
            << "\n";
    }

    out
        << "\n"
        << "Game arguments:\n";

    if(ctx.arguments.empty())
    {
        out
            << "    (none)\n";
    }

    for(const auto& argument : ctx.arguments)
    {
        out
            << "    "
            << argument
            << "\n";
    }

    out
        << "\n"
        << "Environment:\n";

    if(ctx.environment.empty())
    {
        out
            << "    (none)\n";
    }

    for(const auto& [key, value] :
        ctx.environment)
    {
        out
            << "    "
            << key
            << "="
            << value
            << (
                runtime_internal::isReservedEnvironmentName(
                    key
                )
                    ? "  (ignored: managed by RetroDisc)"
                    : ""
            )
            << "\n";
    }

    out
        << "\n"
        << "Wine settings:\n"
        << "    windows version:  "
        << (
            ctx.wine.windowsVersion.empty()
                ? "unchanged"
                : ctx.wine.windowsVersion
        )
        << "\n"
        << "    renderer:         "
        << (
            ctx.wine.graphics.renderer.empty()
                ? "auto"
                : ctx.wine.graphics.renderer
        )
        << "\n"
        << "    virtual desktop:  "
        << enabled(
            ctx.wine.display.virtualDesktop.enabled
        );

    if(ctx.wine.display.virtualDesktop.enabled)
    {
        out
            << " ("
            << ctx.wine.display.virtualDesktop.width
            << "x"
            << ctx.wine.display.virtualDesktop.height
            << ")";
    }

    out
        << "\n"
        << "    esync / fsync / ntsync: "
        << enabled(ctx.wine.sync.esync)
        << " / "
        << enabled(ctx.wine.sync.fsync)
        << " / "
        << enabled(ctx.wine.sync.ntsync)
        << "\n";

    out
        << "\n"
        << "Discord Rich Presence:\n"
        << "    "
        << (
            ctx.options.noDiscord
                ? "disabled (--no-discord)"
                : "enabled"
        )
        << "\n";

    if(!command.empty())
    {
        out
            << "\n"
            << "Command that would be executed:\n"
            << "    "
            << command
            << "\n";
    }

    out
        << "\n";

    if(problems.empty())
    {
        out
            << "Result: OK\n";
    }
    else
    {
        out
            << "Result: "
            << problems.size()
            << " problem(s) found:\n";

        for(const auto& problem : problems)
        {
            out
                << "    - "
                << problem
                << "\n";
        }
    }

    out
        << std::flush;

    return problems.empty();
}


} // namespace main_internal
