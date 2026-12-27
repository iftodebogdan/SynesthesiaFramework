#include "stdafx.h"

#include <SDL3/SDL_main.h>  // Defines the platform's entry point, which calls main()

#include <SynesthesiaCore/app/Framework.h>

int main(int /*argc*/, char* /*argv*/[])
{
    SynesthesiaCore::Framework framework;
    return framework.Run();
}
