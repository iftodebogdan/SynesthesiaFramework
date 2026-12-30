#include "stdafx.h"

#include <algorithm>

#include <SynesthesiaFramework/app/CommandLine.h>

namespace SynesthesiaFramework
{
    std::vector<std::string> CommandLine::ms_arrArguments;

    void CommandLine::Init(const int argc, const char* const* const argv)
    {
        // The first one is the program itself
        for (int i = 1; i < argc; i++)
            ms_arrArguments.push_back(argv[i]);
    }

    bool CommandLine::Has(const std::string& option)
    {
        return std::find(ms_arrArguments.begin(), ms_arrArguments.end(), option) != ms_arrArguments.end();
    }

    const std::string CommandLine::GetValue(const std::string& option)
    {
        const auto it = std::find(ms_arrArguments.begin(), ms_arrArguments.end(), option);
        return it != ms_arrArguments.end() && it + 1 != ms_arrArguments.end() ? *(it + 1) : std::string();
    }
}
