#pragma once

#include <filesystem>

#include "context.hpp"


/*
    ================================================================
    CONFIGURATION PATHS
    ================================================================
*/

std::filesystem::path getHome();


std::filesystem::path getGameConfigDirectory(
    const Context& ctx
);


std::filesystem::path getGameConfigPath(
    const Context& ctx
);


/*
    ================================================================
    DEFAULT CONFIGURATION
    ================================================================
*/

bool createDefaultGameConfig(
    const Context& ctx
);


/*
    Reads the configuration createDefaultGameConfig() would write
    (external config.json next to the executable, otherwise the
    embedded runtime configuration) without writing anything.
    Used by --dry-run.
*/

bool readDefaultGameConfig(
    const Context& ctx,
    std::string& output
);