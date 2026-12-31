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
        App* const pApp = CreateApp();
        const StartupSettings& settings = pApp->GetStartupSettings();

        if (settings.ShowConsole)
            OpenConsole();

        m_szTitle = settings.WindowTitle;
        if (settings.ShowBuildInfo)
            m_szTitle += std::string(" (") + _CONFIGURATION + " - " + GetBuildTimestamp() + ")";

        void* const pWindow = OpenMainWindow();
        std::string error = pWindow ? pApp->InitRenderer(pWindow) : "The window could not be created.";
        if (error.empty() && !pApp->Init())
            error = "The application could not be initialized.";

        if (!error.empty())
        {
            ShowError(error.c_str());
            // Exit without cleaning up, since parts of the application may not have been set up
            std::_Exit(EXIT_FAILURE);
        }

        KeepDisplayAwake(settings.KeepDisplayAwake);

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
            arrThreads.emplace_back([pApp, i, nThreadCount, &nThreadsRunning, &nTotalTicks]
            {
                const unsigned long long startTicks = Time::GetTicks();
                pApp->LoadResources(i, nThreadCount);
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

                // Without the focus, the renderer leaves exclusive fullscreen mode and stops by itself
                if (!IsRenderingPaused() || IsFullscreen())
                    pApp->Draw();
                else
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            else if (nThreadsRunning == 0)
            {
                const std::string loadingError = pApp->GetLoadingError();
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

        pApp->Release();
        delete pApp;

        CloseMainWindow();
        CloseConsole();

        return m_nExitCode;
    }

    void AppWindow::UpdateApp()
    {
        Time::NewFrame(IsUpdatePaused());
        App::GetInstance()->Update(Time::GetDeltaTime());
    }
}
