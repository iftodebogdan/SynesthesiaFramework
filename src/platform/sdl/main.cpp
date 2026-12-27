#include "stdafx.h"

#include <SDL3/SDL_main.h>  // Defines the platform's entry point, which calls main()

#include <SynesthesiaFramework/app/AppWindow.h>

int main(int /*argc*/, char* /*argv*/[])
{
    SynesthesiaFramework::AppWindow window;
    return window.Run();
}
