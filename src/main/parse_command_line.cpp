#include "main_internal.hpp"
#include "context.hpp"

#include "../runtime/runtime_internal.hpp"

#include <algorithm>
#include <cctype>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>


namespace main_internal
{


namespace
{


/*
    ================================================================
    SPLIT ARGUMENTS
    ================================================================

    Splits the value of --args into separate game arguments.
    Whitespace separates arguments; single quotes, double quotes
    and backslashes keep it inside one argument.

        --args "-windowed -width 800 'My Profile'"
*/

bool splitArguments(
    const std::string& text,
    std::vector<std::string>& output,
    std::string& error
)
{
    std::string current;
    bool inToken = false;
    char quote = 0;

    for(std::size_t i = 0; i < text.size(); ++i)
    {
        const char c =
            text[i];

        if(quote != 0)
        {
            if(c == quote)
            {
                quote = 0;
            }
            else if(
                quote == '"' &&
                c == '\\' &&
                i + 1 < text.size() &&
                (
                    text[i + 1] == '"' ||
                    text[i + 1] == '\\'
                )
            )
            {
                current += text[++i];
            }
            else
            {
                current += c;
            }

            continue;
        }

        if(c == '\'' || c == '"')
        {
            quote = c;
            inToken = true;

            continue;
        }

        if(
            c == '\\' &&
            i + 1 < text.size()
        )
        {
            current += text[++i];
            inToken = true;

            continue;
        }

        if(
            std::isspace(
                static_cast<unsigned char>(c)
            )
        )
        {
            if(inToken)
            {
                output.push_back(current);
                current.clear();
                inToken = false;
            }

            continue;
        }

        current += c;
        inToken = true;
    }

    if(quote != 0)
    {
        error =
            std::string("unterminated ") +
            (quote == '"' ? "double" : "single") +
            " quote";

        return false;
    }

    if(inToken)
    {
        output.push_back(current);
    }

    return true;
}


/*
    ================================================================
    RESOLVE PATH
    ================================================================

    Relative paths are resolved against the current working
    directory.
*/

bool resolvePath(
    const std::string& option,
    const std::string& value,
    std::filesystem::path& output
)
{
    output =
        std::filesystem::path(
            value
        );

    if(output.is_relative())
    {
        try
        {
            output =
                std::filesystem::absolute(
                    output
                );
        }
        catch(const std::exception& e)
        {
            std::cerr
                << "Could not resolve "
                << option
                << ":"
                << std::endl
                << "    "
                << e.what()
                << std::endl;

            return false;
        }
    }

    output =
        output.lexically_normal();

    /*
        "/some/dir/" normalizes to "/some/dir/." style paths with a
        trailing separator; drop it so the last component is the
        directory itself.
    */

    if(
        output.has_relative_path() &&
        !output.has_filename()
    )
    {
        output =
            output.parent_path();
    }

    return true;
}


} // namespace


/*
    ================================================================
    COMMAND LINE
    ================================================================
*/

ParseResult parseCommandLine(
    int argc,
    char* argv[],
    Context& ctx
)
{
    CommandLineOptions& options =
        ctx.options;

    for(int i = 1; i < argc; ++i)
    {
        if(argv[i] == nullptr)
        {
            continue;
        }

        std::string argument =
            argv[i];

        /*
            --option=value is accepted as well as --option value.
        */

        std::string inlineValue;
        bool hasInlineValue = false;

        if(
            argument.size() >= 2 &&
            argument[0] == '-' &&
            argument[1] == '-'
        )
        {
            const auto equals =
                argument.find('=');

            if(equals != std::string::npos)
            {
                inlineValue =
                    argument.substr(
                        equals + 1
                    );

                argument.resize(
                    equals
                );

                hasInlineValue = true;
            }
        }


        /*
            Reads the value of the current option.
        */

        const auto takeValue =
            [&](
                const char* description,
                std::string& value
            ) -> bool
            {
                if(hasInlineValue)
                {
                    value =
                        inlineValue;
                }
                else
                {
                    if(
                        i + 1 >= argc ||
                        argv[i + 1] == nullptr
                    )
                    {
                        value.clear();
                    }
                    else
                    {
                        value =
                            argv[++i];
                    }
                }

                if(value.empty())
                {
                    std::cerr
                        << argument
                        << " requires "
                        << description
                        << "."
                        << std::endl;

                    return false;
                }

                return true;
            };


        /*
            Flags must not carry a value.
        */

        const auto rejectValue =
            [&]() -> bool
            {
                if(hasInlineValue)
                {
                    std::cerr
                        << argument
                        << " does not take a value."
                        << std::endl;

                    return false;
                }

                return true;
            };


        /*
            --------------------------------------------------------
            --help / --version
            --------------------------------------------------------
        */

        if(
            argument == "--help" ||
            argument == "-h"
        )
        {
            if(!rejectValue())
            {
                return ParseResult::Error;
            }

            printHelp();

            return ParseResult::Exit;
        }

        if(argument == "--version")
        {
            if(!rejectValue())
            {
                return ParseResult::Error;
            }

            printVersion();

            return ParseResult::Exit;
        }


        /*
            --------------------------------------------------------
            --datapath
            --------------------------------------------------------
        */

        if(argument == "--datapath")
        {
            std::string path;

            if(!takeValue(
                "a directory path",
                path
            ))
            {
                return ParseResult::Error;
            }

            if(!resolvePath(
                "--datapath",
                path,
                ctx.dataPath
            ))
            {
                return ParseResult::Error;
            }

            continue;
        }


        /*
            --------------------------------------------------------
            --runtime
            --------------------------------------------------------
        */

        if(argument == "--runtime")
        {
            std::string value;

            if(!takeValue(
                "a runtime (wine or proton)",
                value
            ))
            {
                return ParseResult::Error;
            }

            std::transform(
                value.begin(),
                value.end(),
                value.begin(),
                [](unsigned char c)
                {
                    return static_cast<char>(
                        std::tolower(c)
                    );
                }
            );

            if(
                value != "wine" &&
                value != "proton"
            )
            {
                std::cerr
                    << "Unknown runtime:"
                    << std::endl
                    << "    "
                    << value
                    << std::endl
                    << "Expected: wine or proton"
                    << std::endl;

                return ParseResult::Error;
            }

            options.runtime =
                value;

            continue;
        }


        /*
            --------------------------------------------------------
            --runtime-path
            --------------------------------------------------------
        */

        if(argument == "--runtime-path")
        {
            std::string value;

            if(!takeValue(
                "a path",
                value
            ))
            {
                return ParseResult::Error;
            }

            std::filesystem::path path;

            if(!resolvePath(
                "--runtime-path",
                value,
                path
            ))
            {
                return ParseResult::Error;
            }

            options.runtimePath =
                path.string();

            continue;
        }


        /*
            --------------------------------------------------------
            --runtime-version
            --------------------------------------------------------
        */

        if(argument == "--runtime-version")
        {
            if(!takeValue(
                "a version",
                options.runtimeVersion
            ))
            {
                return ParseResult::Error;
            }

            continue;
        }


        /*
            --------------------------------------------------------
            --prefix
            --------------------------------------------------------
        */

        if(argument == "--prefix")
        {
            std::string value;

            if(!takeValue(
                "a directory path",
                value
            ))
            {
                return ParseResult::Error;
            }

            if(!resolvePath(
                "--prefix",
                value,
                options.prefix
            ))
            {
                return ParseResult::Error;
            }

            if(
                options.prefix.empty() ||
                options.prefix == options.prefix.root_path()
            )
            {
                std::cerr
                    << "--prefix must not be the filesystem root."
                    << std::endl;

                return ParseResult::Error;
            }

            continue;
        }


        /*
            --------------------------------------------------------
            --args
            --------------------------------------------------------
        */

        if(argument == "--args")
        {
            std::string value;

            if(!takeValue(
                "a string of arguments",
                value
            ))
            {
                return ParseResult::Error;
            }

            std::string error;

            if(!splitArguments(
                value,
                options.arguments,
                error
            ))
            {
                std::cerr
                    << "Invalid --args value: "
                    << error
                    << "."
                    << std::endl;

                return ParseResult::Error;
            }

            continue;
        }


        /*
            --------------------------------------------------------
            --env
            --------------------------------------------------------
        */

        if(argument == "--env")
        {
            std::string value;

            if(!takeValue(
                "a KEY=VALUE pair",
                value
            ))
            {
                return ParseResult::Error;
            }

            const auto equals =
                value.find('=');

            if(
                equals == std::string::npos ||
                equals == 0
            )
            {
                std::cerr
                    << "--env expects KEY=VALUE, got:"
                    << std::endl
                    << "    "
                    << value
                    << std::endl;

                return ParseResult::Error;
            }

            const std::string key =
                value.substr(
                    0,
                    equals
                );

            if(!runtime_internal::validEnvironmentName(
                key
            ))
            {
                std::cerr
                    << "Invalid environment variable name:"
                    << std::endl
                    << "    "
                    << key
                    << std::endl;

                return ParseResult::Error;
            }

            if(runtime_internal::isReservedEnvironmentName(
                key
            ))
            {
                std::cerr
                    << "Warning: "
                    << key
                    << " is managed by RetroDisc."
                    << " --env "
                    << key
                    << " is ignored."
                    << std::endl;

                continue;
            }

            options.environment[key] =
                value.substr(
                    equals + 1
                );

            continue;
        }


        /*
            --------------------------------------------------------
            FLAGS
            --------------------------------------------------------
        */

        if(argument == "--verbose")
        {
            if(!rejectValue())
            {
                return ParseResult::Error;
            }

            options.verbose = true;

            continue;
        }

        if(argument == "--quiet")
        {
            if(!rejectValue())
            {
                return ParseResult::Error;
            }

            options.quiet = true;

            continue;
        }

        if(argument == "--no-discord")
        {
            if(!rejectValue())
            {
                return ParseResult::Error;
            }

            options.noDiscord = true;

            continue;
        }

        if(argument == "--dry-run")
        {
            if(!rejectValue())
            {
                return ParseResult::Error;
            }

            options.dryRun = true;

            continue;
        }


        /*
            --------------------------------------------------------
            UNKNOWN OPTION
            --------------------------------------------------------
        */

        if(
            argument.size() >= 2 &&
            argument[0] == '-' &&
            argument[1] == '-'
        )
        {
            std::cerr
                << "Unknown option:"
                << std::endl
                << "    "
                << argument
                << std::endl
                << "Use --help to list all options."
                << std::endl;

            return ParseResult::Error;
        }


        /*
            --------------------------------------------------------
            STRAY ARGUMENT
            --------------------------------------------------------

            Stray arguments are not an error (they never were),
            but they are not passed to the game either.
        */

        std::cerr
            << "Warning: ignoring unexpected argument: "
            << argv[i]
            << std::endl
            << "         Use --args \"...\" to pass arguments to"
            << " the game."
            << std::endl;
    }


    if(
        options.verbose &&
        options.quiet
    )
    {
        std::cerr
            << "--verbose and --quiet cannot be used together."
            << std::endl;

        return ParseResult::Error;
    }

    return ParseResult::Continue;
}


} // namespace main_internal
