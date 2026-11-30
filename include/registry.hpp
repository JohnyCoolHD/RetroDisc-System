#pragma once

#include "context.hpp"

bool preparePrefix(
    Context& ctx
);

/*
    Computes the prefix paths (and resolves the runtime's base
    prefix) without creating or mounting anything (--dry-run).
*/

bool planPrefix(
    Context& ctx
);

bool syncWineRegistry(
    Context& ctx
);