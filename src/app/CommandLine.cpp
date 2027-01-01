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

    const std::string CommandLine::GetValue(const std::string& option, const unsigned int index)
    {
        const auto it = std::find(ms_arrArguments.begin(), ms_arrArguments.end(), option);
        return ms_arrArguments.end() - it > (int)index + 1 ? *(it + 1 + index) : std::string();
    }

    const float CommandLine::GetFloat(const std::string& option, const unsigned int index)
    {
        return (float)atof(GetValue(option, index).c_str());
    }

    bool CommandLine::IsUnattended()
    {
        return Has("-unattended");
    }

    bool CommandLine::IsDeterministic()
    {
        return Has("-deterministic");
    }

    bool CommandLine::IsTakingScreenshot()
    {
        return Has("-screenshot");
    }
}
