#include "runtime_internal.hpp"
#include "context.hpp"

#include <iostream>
#include <sstream>


namespace runtime_internal
{


/*
    ================================================================
    USER ENVIRONMENT
    ================================================================
*/

bool appendUserEnvironment(
    std::ostringstream& command,
    const Context& ctx
)
{
    for(const auto& [key, value] :
        ctx.environment)
    {
        /*
            These variables are owned by RetroDisc.

            In particular, external configuration must never
            replace the canonical Windows profile.
        */

        if(isReservedEnvironmentName(key))
        {
            continue;
        }

        if(!validEnvironmentName(key))
        {
            std::cerr
                << "Invalid environment variable name:"
                << std::endl
                << "    "
                << key
                << std::endl;

            return false;
        }

        command
            << "export "
            << key
            << "="
            << shellQuote(value)
            << " && ";
    }

    return true;
}


} // namespace runtime_internal
