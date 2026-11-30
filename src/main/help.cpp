#include "main_internal.hpp"
#include "logging.hpp"


namespace main_internal
{


void printVersion()
{
    logging::output()
        << "RetroDisc "
        << RETRODISC_VERSION
        << std::endl;
}


void printHelp()
{
    logging::output()
        << "RetroDisc " << RETRODISC_VERSION << "\n"
        << "Plug 'n' play launcher for portable Windows games"
           " (Wine / Proton).\n"
        << "\n"
        << "Usage:\n"
        << "    RetroDisc [options]\n"
        << "\n"
        << "Persistent data:\n"
        << "    --datapath <dir>           Store saves, prefix changes and"
           " config in <dir>\n"
        << "                               instead of"
           " ~/Games/RetroDisc/<gameId>/.\n"
        << "\n"
        << "Runtime:\n"
        << "    --runtime <wine|proton>    Select the runtime.\n"
        << "    --runtime-path <path>      Use the runtime at <path>.\n"
        << "                               Proton: the proton script or its"
           " directory.\n"
        << "                               Wine:   the wine binary or the"
           " runtime directory\n"
        << "                                       (containing bin/wine).\n"
        << "    --runtime-version <ver>    Select a specific runtime version.\n"
        << "                               Proton: directory name, e.g."
           " \"GE-Proton9-27\".\n"
        << "                               Wine:   searched in"
           " ~/.RetroDisc/runtime/wine,\n"
        << "                                       Lutris and Bottles runner"
           " folders; the\n"
        << "                                       system wine is used if its"
           " version matches.\n"
        << "    --prefix <dir>             Use <dir> directly as the Wine"
           " prefix. No overlay\n"
        << "                               is used and nothing is stored in"
           " the datapath.\n"
        << "                               Proton: <dir> is the compat-data"
           " directory\n"
        << "                               (it contains pfx/).\n"
        << "\n"
        << "Game:\n"
        << "    --args <args>              Extra arguments for the game,"
           " appended to the\n"
        << "                               ones from config.json.\n"
        << "                               Example: --args \"-windowed"
           " -nosound\"\n"
        << "    --env <KEY=VALUE>          Set an environment variable."
           " Can be repeated.\n"
        << "                               Overrides config.json.\n"
        << "\n"
        << "Output and behavior:\n"
        << "    --verbose                  More detailed logs.\n"
        << "    --quiet                    Suppress unnecessary console"
           " output.\n"
        << "    --no-discord               Disable Discord Rich Presence.\n"
        << "    --dry-run                  Show the configuration and the"
           " command that\n"
        << "                               would be run, without starting"
           " the game.\n"
        << "    --help                     Show this help.\n"
        << "    --version                  Show the RetroDisc version.\n"
        << "\n"
        << "Options can also be written as --option=value.\n"
        << "The command line overrides config.json, which overrides"
           " manifest.json.\n"
        << std::flush;
}


} // namespace main_internal
