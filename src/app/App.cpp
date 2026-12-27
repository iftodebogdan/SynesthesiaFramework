#include "stdafx.h"

#include <iostream>
#include <sstream>

#include <Synesthesia3D/Renderer.h>
using namespace Synesthesia3D;

#include <SynesthesiaFramework/app/App.h>
#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/modules/Module.h>
#include <SynesthesiaFramework/render/RenderResource.h>
#include <SynesthesiaFramework/app/Time.h>
using namespace SynesthesiaFramework;
using namespace gmtl;
using namespace std;

App* App::m_pInstance = nullptr;

const char* StartupSettings::WindowTitle = "";
bool StartupSettings::ShowConsole = false;
bool StartupSettings::KeepDisplayAwake = false;
bool StartupSettings::ShowBuildInfo = false;

bool WindowSettings::Fullscreen = false;
bool WindowSettings::Borderless = false;
int WindowSettings::ResolutionIdx = 0;
int WindowSettings::RefreshRateIdx = 0;
bool WindowSettings::VSync = false;

template <typename T> string tostr(const T& t) {
    ostringstream os;
    os << t;
    return os.str();
}

App::App()
    : m_bDisplayModeChanged(false)
    , m_bAppResourcesLoaded(false)
{
    m_pInstance = this;
}

App::~App()
{
    m_pInstance = nullptr;
}

bool App::InitRenderer(void* hWnd)
{
    // Renderer MUST be initialized on the SAME thread as the target window
    Renderer::CreateInstance(API_D3D9);
    //Renderer::CreateInstance(API_D3D9On12);
    //Renderer::CreateInstance(API_NULL);

    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return false;

    return RenderContext->Initialize(hWnd);
}

bool App::Init()
{
    AppWindow* const pWindow = AppWindow::GetInstance();
    Renderer* const RenderContext = Renderer::GetInstance();

    for (Module* const module : m_arrModules)
        if (!module->Init())
            return false;

    if (!OnInit())
        return false;

    BuildSupportedResolutionList();
    SelectResolution(Vec2i(0, 0));
    BuildSupportedRefreshRateList(m_arrSupportedResolutionList[WindowSettings::ResolutionIdx].GetResolution());
    SelectRefreshRate(0);

    m_nLastFrameRes = -1;
    m_vLastFrameViewport = Vec2i(-1, -1);
    m_nLastFrameRefreshRate = -1;
    m_bLastFrameFullscreen = pWindow->IsFullscreen();
    m_bLastFrameBorderless = pWindow->IsBorderlessWindow();
    m_bLastFrameVSync = RenderContext->GetVSyncStatus();

    return true;
}

void App::Release()
{
    OnRelease();
    for (auto it = m_arrModules.rbegin(); it != m_arrModules.rend(); ++it)
        (*it)->Release();

    m_bAppResourcesLoaded = false;

    RenderResource::FreeAll();
    Renderer::DestroyInstance();
}

void App::LoadResources(unsigned int thId, unsigned int thCount)
{
    AppWindow* const pWindow = AppWindow::GetInstance();
    if (!pWindow)
        return;

    bool bAllInitialized = false;
    do
    {
        bAllInitialized = true;
        RenderResource* pInitCandidate = nullptr;

        {
            ThreadSafeList<RenderResource*>::Reader tRenderResourceListReader = RenderResource::GetResourceList().GetReader();
            const vector<RenderResource*>& arrRenderResourceList = tRenderResourceListReader.GetList();
            for (unsigned int i = 0; i < arrRenderResourceList.size(); i++)
            {
                if (!arrRenderResourceList[i]->HasStartedInitialization())
                {
                    pInitCandidate = arrRenderResourceList[i];
                    bAllInitialized = false;
                    break;
                }
            }
        }

        if (pInitCandidate && !pInitCandidate->HasStartedInitialization())
        {
            std::stringstream msg;
            msg << "Thread " << thId << " - ";
            msg << pInitCandidate->GetResourceTypeName() << ": \"" << pInitCandidate->GetDesc() << "\"";
            const unsigned long long startTicks = Time::GetTicks();

            if (!pInitCandidate->Init())
                continue;

            const unsigned long long elapsedTicks = Time::GetTicks() - startTicks;
            cout << msg.str() + " finished in " + tostr((float)(elapsedTicks) / 1000.f) + "ms\n";
        }
    } while (!bAllInitialized);

    // Allow only the first thread to get here to initialize the rest of the resources
    if (m_tResInitMutex.try_lock())
    {
        if (!m_bAppResourcesLoaded)
        {
            std::stringstream msg;
            msg << "Thread " << thId << " - ";
            msg << "Application resources";
            cout << msg.str() + " start\n";

            const unsigned long long startTicks = Time::GetTicks();

            for (Module* const module : m_arrModules)
                module->OnResourcesLoaded();
            OnLoadResources();

            m_bAppResourcesLoaded = true;

            cout << msg.str() + " finished in " + tostr((float)(Time::GetTicks() - startTicks) / 1000.f) + "ms\n";
        }
        m_tResInitMutex.unlock();
    }
}

const std::string App::GetLoadingError() const
{
    const unsigned int maxListed = 10;
    unsigned int failedCount = 0;
    std::string message;

    ThreadSafeList<RenderResource*>::Reader tRenderResourceListReader = RenderResource::GetResourceList().GetReader();
    for (RenderResource* const resource : tRenderResourceListReader.GetList())
        if (resource->HasFailed() && ++failedCount <= maxListed)
            message += std::string("\n") + resource->GetDesc();

    if (failedCount == 0)
        return message;
    if (failedCount > maxListed)
        message += "\n\nand " + tostr(failedCount - maxListed) + " more";

    return "These files could not be loaded:\n" + message;
}

void App::Update(const float fDeltaTime)
{
    if (!Renderer::GetInstance())
        return;

    int cLeft, cTop, cRight, cBottom;
    AppWindow::GetInstance()->GetClientArea(cLeft, cTop, cRight, cBottom);
    m_vViewportSize = Vec2i(cRight - cLeft, cBottom - cTop);

    UpdateDisplayMode();

    for (Module* const module : m_arrModules)
        module->Update(fDeltaTime);
    OnUpdate(fDeltaTime);
}

void App::UpdateDisplayMode()
{
    Renderer* RenderContext = Renderer::GetInstance();
    AppWindow* const pWindow = AppWindow::GetInstance();

    m_bDisplayModeChanged = false;

    if (m_bDeviceLost && RenderContext->GetDeviceState() != DS_NOT_READY)
    {
        m_bDeviceLost = false;
        UpdateSupportedDisplayModes();
    }

    // Update fullscreen resolution setting
    if (m_nLastFrameRes != -1 ||
        m_vLastFrameViewport != Vec2i(-1, -1) ||
        m_nLastFrameRefreshRate != -1)
    {
        if (WindowSettings::ResolutionIdx != m_nLastFrameRes)
        {
            BuildSupportedRefreshRateList(m_arrSupportedResolutionList[WindowSettings::ResolutionIdx].GetResolution());

            SelectRefreshRate(0);
        }
    }

    // Set the size of the backbuffer accordingly
    if (!pWindow->IsRenderingPaused() &&
        (m_bDisplayModePending ||
        m_nLastFrameRes != WindowSettings::ResolutionIdx ||
        m_nLastFrameRefreshRate != WindowSettings::RefreshRateIdx ||
        (m_vLastFrameViewport != m_vViewportSize && !WindowSettings::Fullscreen) ||
        m_bLastFrameFullscreen != WindowSettings::Fullscreen ||
        m_bLastFrameBorderless != WindowSettings::Borderless ||
        m_bLastFrameVSync != WindowSettings::VSync))
    {
        if (!m_bLastFrameFullscreen && WindowSettings::Fullscreen)
            pWindow->OnSwitchToFullscreenMode();
        else if (m_bLastFrameFullscreen && !WindowSettings::Fullscreen)
        {
            if (WindowSettings::Borderless)
                pWindow->OnSwitchToBorderlessWindowedMode();
            else
                pWindow->OnSwitchToWindowedMode();
        }
        else if (!m_bLastFrameBorderless && WindowSettings::Borderless && !WindowSettings::Fullscreen)
            pWindow->OnSwitchToBorderlessWindowedMode();
        else if (m_bLastFrameBorderless && !WindowSettings::Borderless && !WindowSettings::Fullscreen)
            pWindow->OnSwitchToWindowedMode();

        const bool bSuccess = RenderContext->SetDisplayResolution(
            WindowSettings::Fullscreen ? m_arrSupportedResolutionList[WindowSettings::ResolutionIdx].GetResolution() : m_vViewportSize,
            Vec2i(0, 0),
            WindowSettings::Fullscreen,
            m_arrSupportedRefreshRateList[WindowSettings::RefreshRateIdx].GetRefreshRate(),
            WindowSettings::VSync);

        m_nLastFrameRes = WindowSettings::ResolutionIdx;
        m_nLastFrameRefreshRate = WindowSettings::RefreshRateIdx;
        m_vLastFrameViewport = m_vViewportSize;
        m_bLastFrameFullscreen = WindowSettings::Fullscreen;
        m_bLastFrameBorderless = WindowSettings::Borderless;
        m_bLastFrameVSync = WindowSettings::VSync;

        m_bDisplayModeChanged = true;

        // Try again when the device is back, but not if the display refuses the mode
        m_bDisplayModePending = !bSuccess && RenderContext->GetDeviceState() == DS_NOT_READY;
        if (!bSuccess && !m_bDisplayModePending && WindowSettings::Fullscreen)
        {
            WindowSettings::Fullscreen = false;
            WindowSettings::Borderless = true;
        }
    }
}

void App::Draw()
{
    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    // For maximum parallelism, swap buffers at the beginning of the next CPU frame,
    // so as the GPU has as much time as possible to process the last frame.
    if (RenderContext->GetDeviceState() == DS_PRESENTING)
    {
        RenderContext->SwapBuffers();
    }

    if (RenderContext->BeginFrame())
    {
        OnDraw();
        RenderContext->EndFrame();
    }
    else
        m_bDeviceLost = true;
}

void App::UpdateSupportedDisplayModes()
{
    const Vec2i resolution = m_arrSupportedResolutionList[WindowSettings::ResolutionIdx].GetResolution();
    const unsigned int refreshRate = m_arrSupportedRefreshRateList[WindowSettings::RefreshRateIdx].GetRefreshRate();

    BuildSupportedResolutionList();
    SelectResolution(resolution);
    BuildSupportedRefreshRateList(m_arrSupportedResolutionList[WindowSettings::ResolutionIdx].GetResolution());
    SelectRefreshRate(refreshRate);

    m_nLastFrameRes = WindowSettings::ResolutionIdx;
    m_bDisplayModePending = true;
}

void App::SelectResolution(const Vec2i preferred)
{
    int highest = 0;
    for (unsigned int i = 0; i < m_arrSupportedResolutionList.size(); i++)
    {
        const Vec2i resolution = m_arrSupportedResolutionList[i].GetResolution();
        if (resolution == preferred)
        {
            WindowSettings::ResolutionIdx = i;
            return;
        }

        if (resolution[0] * resolution[1] > highest)
        {
            highest = resolution[0] * resolution[1];
            WindowSettings::ResolutionIdx = i;
        }
    }
}

void App::SelectRefreshRate(const unsigned int preferred)
{
    unsigned int highest = 0;
    for (unsigned int i = 0; i < m_arrSupportedRefreshRateList.size(); i++)
    {
        const unsigned int refreshRate = m_arrSupportedRefreshRateList[i].GetRefreshRate();
        if (refreshRate == preferred)
        {
            WindowSettings::RefreshRateIdx = i;
            return;
        }

        if (refreshRate > highest)
        {
            highest = refreshRate;
            WindowSettings::RefreshRateIdx = i;
        }
    }
}

bool App::GetSupportedResolutionList(void* data, unsigned int idx, const char** out_text)
{
    return ((App*)data)->GetSupportedResolutionListImpl(idx, out_text);
}

bool App::GetSupportedResolutionListImpl(unsigned int idx, const char** out_text)
{
    if (idx < m_arrSupportedResolutionList.size())
    {
        if (out_text)
        {
            *out_text = m_arrSupportedResolutionList[idx].GetResolutionDesc();
        }

        return true;
    }

    return false;
}

void App::BuildSupportedResolutionList()
{
    m_arrSupportedResolutionList.clear();

    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    const std::vector<DeviceCaps::SupportedScreenFormat>& arrSupportedScreenFormats = RenderContext->GetDeviceCaps().arrSupportedScreenFormats;

    for (unsigned int i = 0; i < arrSupportedScreenFormats.size(); i++)
    {
        if (RenderContext->GetBackBufferFormat() != arrSupportedScreenFormats[i].ePixelFormat)
            continue;

        const Vec2i size(arrSupportedScreenFormats[i].nWidth, arrSupportedScreenFormats[i].nHeight);

        bool alreadyAdded = false;
        for (unsigned int j = 0; j < m_arrSupportedResolutionList.size(); j++)
        {
            if (m_arrSupportedResolutionList[j].GetResolution() == size)
            {
                alreadyAdded = true;
                break;
            }
        }

        if (!alreadyAdded)
            m_arrSupportedResolutionList.push_back({ size, tostr(size[0]) + "x" + tostr(size[1]) });
    }
}

bool App::GetSupportedRefreshRateList(void* data, unsigned int idx, const char** out_text)
{
    return ((App*)data)->GetSupportedRefreshRateListImpl(idx, out_text);
}

bool App::GetSupportedRefreshRateListImpl(unsigned int idx, const char** out_text)
{
    if (idx < m_arrSupportedRefreshRateList.size())
    {
        if (out_text)
        {
            *out_text = m_arrSupportedRefreshRateList[idx].GetRefreshRateDesc();
        }

        return true;
    }

    return false;
}

void App::BuildSupportedRefreshRateList(const Vec2i resolution)
{
    m_arrSupportedRefreshRateList.clear();

    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    const std::vector<DeviceCaps::SupportedScreenFormat>& arrSupportedScreenFormats = RenderContext->GetDeviceCaps().arrSupportedScreenFormats;

    for (unsigned int i = 0; i < arrSupportedScreenFormats.size(); i++)
    {
        if (RenderContext->GetBackBufferFormat() == arrSupportedScreenFormats[i].ePixelFormat &&
            Vec2i(arrSupportedScreenFormats[i].nWidth, arrSupportedScreenFormats[i].nHeight) == resolution)
        {
            const unsigned int refreshRate = arrSupportedScreenFormats[i].nRefreshRate;
            m_arrSupportedRefreshRateList.push_back({ refreshRate, tostr(refreshRate) });
        }
    }
}
