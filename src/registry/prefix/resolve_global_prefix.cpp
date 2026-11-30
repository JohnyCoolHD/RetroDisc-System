#include "prefix_internal.hpp"
#include "context.hpp"
#include "runtime.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>


namespace prefix_internal
{


/*
    ================================================================
    RESOLVE GLOBAL PREFIX
    ================================================================
*/

bool resolveGlobalPrefix(
    Context& ctx,
    std::string& versionIdentifier
)
{
    const auto home =
        getHome();


    if(home.empty())
    {
        std::cerr
            << "Could not determine HOME directory."
            << std::endl;

        return false;
    }


    const std::string runtimeFolder =
        ctx.runtime.empty()
            ? std::string("wine")
            : ctx.runtime;

    const bool useProton =
        (runtimeFolder == "proton");


    if(useProton)
    {
        const auto proton =
            resolveProton(ctx);

        if(proton.empty())
        {
            std::cerr
                << "Could not find Proton for global base prefix."
                << std::endl;

            return false;
        }

        std::error_code canonicalError;

        const auto canonicalProton =
            std::filesystem::weakly_canonical(
                proton,
                canonicalError
            );

        ctx.resolvedProtonPath =
            canonicalError
                ? proton
                : canonicalProton;
    }


    versionIdentifier =
        useProton
            ? resolveProtonVersionIdentifier(
                ctx.resolvedProtonPath
            )
            : resolveWineVersionIdentifier();


    ctx.globalPrefixDirectory =
        resolveGlobalPrefixDirectory(
            home,
            runtimeFolder,
            versionIdentifier
        );

    return true;
}


} // namespace prefix_internal
