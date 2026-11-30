#pragma once

#include "filesystem.hpp"


/*
============================================================
PROTON
============================================================
*/

std::filesystem::path resolveProton(
    const Context& ctx
);


/*
============================================================
RUNTIME RESOLUTION
============================================================

Resolves the selected Wine or Proton (including
--runtime-path / --runtime-version). Must run before the
filesystem and the prefix are prepared.
*/

bool resolveRuntime(
    Context& ctx
);


/*
============================================================
LAUNCH COMMAND (DRY RUN)
============================================================

Builds the command launchGame() would execute without running
it. Empty if it cannot be built.
*/

std::string describeLaunchCommand(
    Context& ctx
);


/*
============================================================
GAME LAUNCH
============================================================

The public launch function is intentionally called:

    launchGame()

*/

bool launchGame(
    Context& ctx
);