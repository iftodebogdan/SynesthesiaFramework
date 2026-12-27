#include "stdafx.h"

#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/app/App.h>
#include <SynesthesiaFramework/app/Input.h>
#include <SynesthesiaFramework/app/Time.h>

namespace SynesthesiaFramework
{
    AppWindow* AppWindow::m_pInstance = nullptr;

    int AppWindow::Run()
    {
        AppMain = CreateApp();

        if (StartupSettings::ShowConsole)
            OpenConsole();

        m_szTitle = StartupSettings::WindowTitle;
        if (StartupSettings::ShowBuildInfo)
            m_szTitle += std::string(" (") + _CONFIGURATION + "|" + _PLATFORM + " - " + GetBuildTimestamp() + ")";

        void* const pWindow = OpenMainWindow();
        const char* szError = nullptr;
        if (!pWindow)
            szError = "The window could not be created.";
        else if (!AppMain->InitRenderer(pWindow))
            szError = "The graphics device could not be created.\n\n"
                "Make sure that the graphics driver is installed. This can also happen while the PC is locked, "
                "or when a Remote Desktop session is disconnected.";
        else if (!AppMain->Init())
            szError = "The application could not be initialized.";

        if (szError)
        {
            ShowError(szError);
            // Exit without cleaning up, since parts of the application may not have been set up
            std::_Exit(EXIT_FAILURE);
        }

        KeepDisplayAwake(StartupSettings::KeepDisplayAwake);

        unsigned int nThreadCount = std::thread::hardware_concurrency();
        if (nThreadCount < 1)
            nThreadCount = 1;

        std::cout << "Starting " << nThreadCount << " threads for loading resources." << std::endl << std::endl;

        std::atomic<unsigned int> nThreadsRunning{ nThreadCount };
        std::atomic<unsigned long long> nTotalTicks{ 0 };
        const unsigned long long startLoadingTicks = Time::GetTicks();

        std::vector<std::thread> arrThreads;
        for (unsigned int i = 0; i < nThreadCount; i++)
        {
            arrThreads.emplace_back([i, nThreadCount, &nThreadsRunning, &nTotalTicks]
            {
                const unsigned long long startTicks = Time::GetTicks();
                AppMain->LoadResources(i, nThreadCount);
                nTotalTicks += Time::GetTicks() - startTicks;
                nThreadsRunning--;
            });
        }

        while (!m_bQuit)
        {
            Input::NewFrame();
            ProcessMessages();

            if (m_bAppReady)
            {
                UpdateApp();

                if (!IsRenderingPaused())
                    AppMain->Draw();
                else
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            else if (nThreadsRunning == 0)
            {
                const std::string loadingError = AppMain->GetLoadingError();
                if (!loadingError.empty())
                {
                    ShowError(loadingError.c_str());
                    m_nExitCode = EXIT_FAILURE;
                    Quit();
                    continue;
                }

                std::cout << std::endl << "Resources successfully loaded in " << (float)(Time::GetTicks() - startLoadingTicks) / 1000000.f << " seconds. Total CPU time: " << (float)nTotalTicks / 1000000.f << " seconds." << std::endl;
#ifndef _DEBUG
                CloseConsole();
#endif
                ShowMainWindow();
                m_bAppReady = true;
            }
            else
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }

        for (std::thread& thread : arrThreads)
            thread.join();

        AppMain->Release();
        delete AppMain;
        AppMain = nullptr;

        CloseMainWindow();
        CloseConsole();

        return m_nExitCode;
    }

    void AppWindow::UpdateApp()
    {
        Time::NewFrame(IsUpdatePaused());
        AppMain->Update(Time::GetDeltaTime());
    }
}
