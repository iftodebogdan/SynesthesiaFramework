#pragma once

#include <SynesthesiaFramework/app/App.h>

void SetCommandLine(const std::vector<const char*>& options);

// Runs the application that the function creates, without a visible window or a graphics card, until it quits.
// Returns the exit code. Cannot be used for two applications at the same time.
int RunApp(const std::function<SynesthesiaFramework::App*()>& create, const std::vector<const char*>& moreOptions = {});
