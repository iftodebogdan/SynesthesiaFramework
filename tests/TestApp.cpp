#include "stdafx.h"
#include "TestApp.h"

#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/app/CommandLine.h>
using namespace SynesthesiaFramework;

static std::function<App*()> s_create;

App* SynesthesiaFramework::CreateApp()
{
    return s_create();
}

void SetCommandLine(const std::vector<const char*>& options)
{
    std::vector<const char*> arguments = { "program.exe" };
    arguments.insert(arguments.end(), options.begin(), options.end());
    CommandLine::Init((int)arguments.size(), arguments.data());
}

int RunApp(const std::function<App*()>& create, const std::vector<const char*>& moreOptions)
{
    std::vector<const char*> options = moreOptions; // first, so that another "-api" wins
    options.insert(options.end(), { "-unattended", "-api", "null" });
    SetCommandLine(options);
    s_create = create;

    std::cout.setstate(std::ios::failbit); // without the loading log
    const int exitCode = AppWindow().Run();
    std::cout.clear();
    return exitCode;
}
