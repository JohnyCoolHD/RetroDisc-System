#pragma once

#include <string>

#include "context.hpp"


#ifndef RETRODISC_VERSION
#define RETRODISC_VERSION "unknown"
#endif


namespace main_internal
{


/*
    ================================================================
    DISCORD APPLICATION
    ================================================================
*/

constexpr const char* DISCORD_APPLICATION_ID =
    "1536835815546822716";


/*
    Proton build used when --runtime proton is given but neither
    config.json nor the command line names a Proton version.
*/

constexpr const char* DEFAULT_PROTON_VERSION =
    "Proton - Experimental";


/*
    ================================================================
    LINUX PROCESS NAME
    ================================================================
*/

void setProcessName(
    const std::string& gameName
);


/*
    ================================================================
    COMMAND LINE
    ================================================================
*/

enum class ParseResult
{
    Continue,   // run normally
    Exit,       // --help / --version: exit with 0
    Error       // invalid arguments: exit with 1
};

ParseResult parseCommandLine(
    int argc,
    char* argv[],
    Context& ctx
);

void printHelp();

void printVersion();

/*
    Applies the parsed command line on top of manifest and config.
    Must be called after loadConfig().
*/

bool applyCommandLineOptions(
    Context& ctx
);


/*
    ================================================================
    DRY RUN
    ================================================================

    Prints the effective configuration and the command that would
    be executed, without mounting, creating or starting anything.
    Returns false if problems were found.
*/

bool runDryRun(
    Context& ctx
);


} // namespace main_internal
