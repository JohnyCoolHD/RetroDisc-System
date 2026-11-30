#include "runtime_internal.hpp"
#include "context.hpp"
#include "logging.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include <unistd.h>


namespace runtime_internal
{


namespace
{


bool isExecutableFile(
    const std::filesystem::path& path
)
{
    std::error_code ec;

    return
        std::filesystem::is_regular_file(
            path,
            ec
        ) &&
        !ec &&
        ::access(
            path.c_str(),
            X_OK
        ) == 0;
}


/*
    A wine binary, or a runtime directory containing one.
*/

std::filesystem::path findWineBinary(
    const std::filesystem::path& base
)
{
    std::error_code ec;

    if(isExecutableFile(base))
    {
        return base;
    }

    if(!std::filesystem::is_directory(
        base,
        ec
    ))
    {
        return {};
    }

    const std::vector<std::filesystem::path> candidates =
    {
        base / "bin" / "wine",
        base / "wine",
        base / "files" / "bin" / "wine"
    };

    for(const auto& candidate : candidates)
    {
        if(isExecutableFile(candidate))
        {
            return candidate;
        }
    }

    return {};
}


std::string readCommandOutput(
    const std::string& command
)
{
    std::array<char, 256> buffer{};
    std::string output;

    FILE* pipe =
        popen(
            command.c_str(),
            "r"
        );

    if(pipe == nullptr)
    {
        return {};
    }

    while(
        fgets(
            buffer.data(),
            static_cast<int>(buffer.size()),
            pipe
        ) != nullptr
    )
    {
        output += buffer.data();
    }

    if(pclose(pipe) != 0)
    {
        return {};
    }

    while(
        !output.empty() &&
        (
            output.back() == '\n' ||
            output.back() == '\r'
        )
    )
    {
        output.pop_back();
    }

    return output;
}


} // namespace


/*
    ================================================================
    RESOLVE WINE
    ================================================================
*/

bool resolveWine(
    Context& ctx
)
{
    ctx.resolvedWinePath.clear();

    std::filesystem::path binary;


    /*
        ============================================================
        EXPLICIT PATH
        ============================================================
    */

    if(!ctx.winePath.empty())
    {
        binary =
            findWineBinary(
                ctx.winePath
            );

        if(binary.empty())
        {
            std::cerr
                << "Wine runtime path is invalid:"
                << std::endl
                << "    "
                << ctx.winePath
                << std::endl
                << "Expected the wine binary or a directory"
                << " containing bin/wine."
                << std::endl;

            return false;
        }
    }


    /*
        ============================================================
        VERSION
        ============================================================
    */

    else if(!ctx.wineVersion.empty())
    {
        const auto home =
            getHome();

        std::vector<std::filesystem::path> roots;

        if(!home.empty())
        {
            roots =
            {
                home / ".RetroDisc" / "runtime" / "wine" /
                    ctx.wineVersion,

                home / ".local" / "share" / "lutris" /
                    "runners" / "wine" / ctx.wineVersion,

                home / ".local" / "share" / "bottles" /
                    "runners" / ctx.wineVersion,

                home / ".var" / "app" / "com.usebottles.bottles" /
                    "data" / "bottles" / "runners" /
                    ctx.wineVersion
            };
        }

        for(const auto& root : roots)
        {
            logging::verbose()
                << "Searching Wine "
                << ctx.wineVersion
                << ": "
                << root
                << std::endl;

            binary =
                findWineBinary(
                    root
                );

            if(!binary.empty())
            {
                break;
            }
        }

        /*
            The wine from PATH is fine if it is the requested
            version.
        */

        bool systemWineMatches = false;

        if(binary.empty())
        {
            std::string installed =
                readCommandOutput(
                    "wine --version 2>/dev/null"
                );

            std::string wanted =
                ctx.wineVersion;

            const std::string prefix =
                "wine-";

            for(std::string* text : {&installed, &wanted})
            {
                if(text->rfind(prefix, 0) == 0)
                {
                    text->erase(
                        0,
                        prefix.size()
                    );
                }
            }

            systemWineMatches =
                !installed.empty() &&
                installed.find(wanted) !=
                    std::string::npos;

            if(!systemWineMatches)
            {
                std::cerr
                    << "Wine version not found:"
                    << std::endl
                    << "    "
                    << ctx.wineVersion
                    << std::endl;

                std::cerr
                    << "Searched:"
                    << std::endl;

                for(const auto& root : roots)
                {
                    std::cerr
                        << "    "
                        << root
                        << std::endl;
                }

                std::cerr
                    << "    wine from PATH ("
                    << (
                        installed.empty()
                            ? std::string("not found")
                            : installed
                    )
                    << ")"
                    << std::endl;

                return false;
            }
        }
    }


    /*
        ============================================================
        APPLY
        ============================================================
    */

    if(binary.empty())
    {
        return true;
    }

    std::error_code ec;

    const auto canonical =
        std::filesystem::canonical(
            binary,
            ec
        );

    ctx.resolvedWinePath =
        ec
            ? binary
            : canonical;

    const auto binaryDirectory =
        ctx.resolvedWinePath.parent_path();

    std::string path =
        binaryDirectory.string();

    const char* currentPath =
        std::getenv("PATH");

    if(
        currentPath != nullptr &&
        *currentPath != '\0'
    )
    {
        path += ":";
        path += currentPath;
    }

    ::setenv(
        "PATH",
        path.c_str(),
        1
    );

    const auto wineServer =
        binaryDirectory / "wineserver";

    if(isExecutableFile(wineServer))
    {
        ::setenv(
            "WINESERVER",
            wineServer.c_str(),
            1
        );
    }

    return true;
}


} // namespace runtime_internal
