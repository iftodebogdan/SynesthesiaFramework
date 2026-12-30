#pragma once

#include <string>
#include <vector>

namespace SynesthesiaFramework
{
    // The options that the application was started with, such as "-api d3d11"
    class CommandLine
    {
    public:
        // Called by the framework's main()
        static void Init(const int argc, const char* const* const argv);

        static bool Has(const std::string& option);

        // What follows the option, or an empty string
        static const std::string GetValue(const std::string& option);

    private:
        static std::vector<std::string> ms_arrArguments;
    };
}
