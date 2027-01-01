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

        // What follows the option, or an empty string. An option can have several values
        static const std::string GetValue(const std::string& option, const unsigned int index = 0);
        static const float GetFloat(const std::string& option, const unsigned int index = 0);

        // Nobody is there to use the application or to close its dialogs
        static bool IsUnattended();
        // Two runs draw the same, so leave out what would differ, such as film grain
        static bool IsDeterministic();
        static bool IsTakingScreenshot();

    private:
        static std::vector<std::string> ms_arrArguments;
    };
}
