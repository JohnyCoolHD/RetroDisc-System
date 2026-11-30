#pragma once

#include <ostream>


/*
    ================================================================
    LOGGING
    ================================================================

    Three levels:

        Quiet   - everything RetroDisc writes to std::cout is
                  suppressed. Errors and warnings (std::cerr) stay.
        Normal  - the regular output.
        Verbose - regular output plus additional diagnostics
                  written through logging::verbose().

    logging::output() always reaches the real standard output,
    regardless of the level. It is used for --help, --version and
    the --dry-run report, which are the whole point of those calls.
*/

namespace logging
{

enum class Level
{
    Quiet,
    Normal,
    Verbose
};

void initialize(
    Level level
);

Level level();

bool isQuiet();

bool isVerbose();

/* std::cout in verbose mode, otherwise a stream that discards. */
std::ostream& verbose();

/* The real standard output, never silenced. */
std::ostream& output();

} // namespace logging
