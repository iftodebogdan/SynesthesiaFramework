#include "stdafx.h"

#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ResourceManager.h>
#include <Synesthesia3D/Texture.h>

#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/app/App.h>
#include <SynesthesiaFramework/app/CommandLine.h>
#include <SynesthesiaFramework/app/Input.h>
#include <SynesthesiaFramework/app/Time.h>

namespace SynesthesiaFramework
{
    AppWindow* AppWindow::m_pInstance = nullptr;

    int AppWindow::Run()
    {
        if (CommandLine::IsUnattended())
            DisableDialogs();

        App* const pApp = CreateApp();
        const StartupSettings& settings = pApp->GetStartupSettings();

        if (settings.ShowConsole && !CommandLine::IsUnattended())
            OpenConsole();

        m_szTitle = settings.WindowTitle;
        if (settings.ShowBuildInfo)
            m_szTitle += std::string(" (") + _CONFIGURATION + " - " + GetBuildTimestamp() + ")";

        void* const pWindow = OpenMainWindow();
        std::string error = pWindow ? pApp->InitRenderer(pWindow) : "The window could not be created.";

        const int nScreenshotFrame = atoi(CommandLine::GetValue("-screenshot", 1).c_str());
        if (error.empty() && CommandLine::IsTakingScreenshot() && nScreenshotFrame < 1)
            error = "The option -screenshot needs a file and the number of a frame, for example: -screenshot picture.png 30";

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

        int nFrame = 0;
        while (!m_bQuit)
        {
            Input::NewFrame();
            ProcessMessages();

            if (m_bAppReady)
            {
                UpdateApp();

                // Without the focus, the renderer leaves exclusive fullscreen mode and stops by itself
                if (!IsRenderingPaused() || IsFullscreen())
                {
                    pApp->Draw();
                    nFrame++;
                }
                else
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));

                if (CommandLine::IsTakingScreenshot() && nFrame == nScreenshotFrame)
                {
                    if (!SaveScreenshot())
                    {
                        ShowError("The screenshot could not be saved.");
                        m_nExitCode = EXIT_FAILURE;
                    }
                    Quit();
                }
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
                if (!CommandLine::IsUnattended())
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

    bool AppWindow::SaveScreenshot()
    {
        using namespace Synesthesia3D;

        Renderer* const pRenderer = Renderer::GetInstance();
        ResourceManager* const pResMan = pRenderer->GetResourceManager();
        const PixelFormat format = pRenderer->GetBackBufferFormat();
        const bool bRedFirst = format == PF_A8B8G8R8;
        if (pRenderer->GetDeviceState() != DS_PRESENTING || (!bRedFirst && format != PF_A8R8G8B8 && format != PF_X8R8G8B8))
            return false;

        const gmtl::Vec2i size = pRenderer->GetDisplayResolution();
        Handle<Texture> hCopy = pResMan->CreateTexture(format, TT_2D, size[0], size[1], 1, 1);
        Texture* const pCopy = pResMan->GetTexture(hCopy);
        const bool bSaved = pRenderer->CopyBackBuffer(pCopy) &&
            SavePNG(CommandLine::GetValue("-screenshot"), pCopy->GetMipData(), size[0], size[1], bRedFirst);
        pResMan->ReleaseTexture(hCopy);

        return bSaved;
    }
}
