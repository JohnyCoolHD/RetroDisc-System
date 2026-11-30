#include "logging.hpp"

#include <iostream>
#include <streambuf>


namespace logging
{

namespace
{

Level currentLevel =
    Level::Normal;

std::streambuf* originalBuffer =
    nullptr;


std::streambuf* standardOutputBuffer()
{
    if(originalBuffer == nullptr)
    {
        originalBuffer =
            std::cout.rdbuf();
    }

    return originalBuffer;
}


std::ostream& discardStream()
{
    static std::ostream sink(
        nullptr
    );

    return sink;
}

} // namespace


void initialize(
    Level level
)
{
    currentLevel =
        level;

    /*
        Capture the real buffer before anything can silence it.
    */

    std::streambuf* buffer =
        standardOutputBuffer();

    if(level == Level::Quiet)
    {
        std::cout.rdbuf(
            nullptr
        );
    }
    else
    {
        std::cout.rdbuf(
            buffer
        );
    }
}


Level level()
{
    return currentLevel;
}


bool isQuiet()
{
    return currentLevel == Level::Quiet;
}


bool isVerbose()
{
    return currentLevel == Level::Verbose;
}


std::ostream& verbose()
{
    if(currentLevel == Level::Verbose)
    {
        return std::cout;
    }

    return discardStream();
}


std::ostream& output()
{
    static std::ostream out(
        standardOutputBuffer()
    );

    static const bool configured =
        (
            out.setf(std::ios::unitbuf),
            true
        );

    (void)configured;

    return out;
}

} // namespace logging
