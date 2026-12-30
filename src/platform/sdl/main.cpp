#include "stdafx.h"

#include <SDL3/SDL_main.h>  // Defines the platform's entry point, which calls main()

#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/app/CommandLine.h>

int main(int argc, char* argv[])
{
    SynesthesiaFramework::CommandLine::Init(argc, argv);
    SynesthesiaFramework::AppWindow window;
    return window.Run();
}
