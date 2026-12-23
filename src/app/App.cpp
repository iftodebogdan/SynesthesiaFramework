/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   App.cpp
 *      Author: Bogdan Iftode
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
=============================================================================*/

#include "stdafx.h"

#include <iostream>
#include <sstream>

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ResourceManager.h>
using namespace Synesthesia3D;

#include <SynesthesiaCore/app/App.h>
#include <SynesthesiaCore/app/Framework.h>
#include <SynesthesiaCore/modules/Module.h>
#include <SynesthesiaCore/render/RenderResource.h>
#include <SynesthesiaCore/app/Time.h>
using namespace SynesthesiaCore;
using namespace gmtl;
using namespace std;

App* SynesthesiaCore::AppMain = nullptr;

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
    , m_bInputCaptured(false)
    , m_bAppResourcesLoaded(false)
    , m_pInputManager(new gainput::InputManager())
{

}

App::~App()
{
    delete m_pInputManager;
}

bool App::Init(void* hWnd)
{
    Framework* const pFW = Framework::GetInstance();

    // Renderer MUST be initialized on the SAME thread as the target window
    Renderer::CreateInstance(API_D3D9);
    //Renderer::CreateInstance(API_D3D9On12);
    //Renderer::CreateInstance(API_NULL);

    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return false;

    RenderContext->Initialize(hWnd);

    ResourceManager* ResourceMgr = RenderContext->GetResourceManager();
    if (!ResourceMgr)
        return false;

    for (Module* const module : m_arrModules)
        if (!module->Init())
            return false;

    if (!OnInit())
        return false;

    // Build a list of all available resolutions
    BuildSupportedResolutionList();

    // Set the highest resolution available (hopefully it's the native one...)
    for (unsigned int i = 0, bestRes = 0; i < m_arrSupportedResolutionList.size(); i++)
    {
        const unsigned int resolution = m_arrSupportedResolutionList[i].GetResolution()[0] * m_arrSupportedResolutionList[i].GetResolution()[1];
        if (bestRes < resolution)
        {
            bestRes = resolution;
            WindowSettings::ResolutionIdx = i;
        }
    }

    // Build a list of all available refresh rates for the specified resolution
    BuildSupportedRefreshRateList(m_arrSupportedResolutionList[WindowSettings::ResolutionIdx].GetResolution());

    // Set the highest available refresh rate for the selected resolution
    for (unsigned int i = 0, bestRefreshRate = 0; i < m_arrSupportedRefreshRateList.size(); i++)
    {
        const unsigned int refreshRate = m_arrSupportedRefreshRateList[i].GetRefreshRate();
        if (bestRefreshRate < refreshRate)
        {
            bestRefreshRate = refreshRate;
            WindowSettings::RefreshRateIdx = i;
        }
    }

    m_nLastFrameRes = -1;
    m_vLastFrameViewport = Vec2i(-1, -1);
    m_nLastFrameRefreshRate = -1;
    m_bLastFrameFullscreen = pFW->IsFullscreen();
    m_bLastFrameBorderless = pFW->IsBorderlessWindow();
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
    Framework* const pFW = Framework::GetInstance();
    if (!pFW)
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

        //pFW->Sleep(1); // sleep 1 ms so as not to hog CPU time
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

void App::Update(const float fDeltaTime)
{
    if (!Renderer::GetInstance())
        return;

    int cLeft, cTop, cRight, cBottom;
    Framework::GetInstance()->GetClientArea(cLeft, cTop, cRight, cBottom);
    m_vViewportSize = Vec2i(cRight - cLeft, cBottom - cTop);

    UpdateDisplayMode();

    for (Module* const module : m_arrModules)
        module->Update(fDeltaTime);
    OnUpdate(fDeltaTime);
}

void App::UpdateDisplayMode()
{
    Renderer* RenderContext = Renderer::GetInstance();
    Framework* const pFW = Framework::GetInstance();

    m_bDisplayModeChanged = false;

    // Update fullscreen resolution setting
    if (m_nLastFrameRes != -1 ||
        m_vLastFrameViewport != Vec2i(-1, -1) ||
        m_nLastFrameRefreshRate != -1)
    {
        if (WindowSettings::ResolutionIdx != m_nLastFrameRes)
        {
            BuildSupportedRefreshRateList(m_arrSupportedResolutionList[WindowSettings::ResolutionIdx].GetResolution());

            // Set the highest available refresh rate for the selected resolution
            for (unsigned int i = 0, bestRefreshRate = 0; i < m_arrSupportedRefreshRateList.size(); i++)
            {
                const unsigned int refreshRate = m_arrSupportedRefreshRateList[i].GetRefreshRate();
                if (bestRefreshRate < refreshRate)
                {
                    bestRefreshRate = refreshRate;
                    WindowSettings::RefreshRateIdx = i;
                }
            }
        }
    }

    // Set the size of the backbuffer accordingly
    if (!pFW->IsRenderingPaused() &&
        (m_nLastFrameRes != WindowSettings::ResolutionIdx ||
        m_nLastFrameRefreshRate != WindowSettings::RefreshRateIdx ||
        (m_vLastFrameViewport != m_vViewportSize && !WindowSettings::Fullscreen) ||
        m_bLastFrameFullscreen != WindowSettings::Fullscreen ||
        m_bLastFrameBorderless != WindowSettings::Borderless ||
        m_bLastFrameVSync != WindowSettings::VSync))
    {
        if (!m_bLastFrameFullscreen && WindowSettings::Fullscreen)
            pFW->OnSwitchToFullscreenMode();
        else if (m_bLastFrameFullscreen && !WindowSettings::Fullscreen)
        {
            if (WindowSettings::Borderless)
                pFW->OnSwitchToBorderlessWindowedMode();
            else
                pFW->OnSwitchToWindowedMode();
        }
        else if (!m_bLastFrameBorderless && WindowSettings::Borderless && !WindowSettings::Fullscreen)
            pFW->OnSwitchToBorderlessWindowedMode();
        else if (m_bLastFrameBorderless && !WindowSettings::Borderless && !WindowSettings::Fullscreen)
            pFW->OnSwitchToWindowedMode();

        RenderContext->SetDisplayResolution(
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
    for (unsigned int i = 0; i < m_arrSupportedResolutionList.size(); i++)
    {
        delete[] m_arrSupportedResolutionList[i].GetResolutionDesc();
    }
    m_arrSupportedResolutionList.clear();

    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    const std::vector<DeviceCaps::SupportedScreenFormat>& arrSupportedScreenFormats = RenderContext->GetDeviceCaps().arrSupportedScreenFormats;

    for (unsigned int i = 0; i < arrSupportedScreenFormats.size(); i++)
    {
        bool alreadyAdded = false;
        for (unsigned int j = 0; j < m_arrSupportedResolutionList.size(); j++)
        {
            if (RenderContext->GetBackBufferFormat() == arrSupportedScreenFormats[i].ePixelFormat &&
                m_arrSupportedResolutionList[j].GetResolution() == Vec2i(arrSupportedScreenFormats[i].nWidth, arrSupportedScreenFormats[i].nHeight))
            {
                alreadyAdded = true;
                break;
            }
        }

        if (!alreadyAdded)
        {
            const unsigned int maxResolutionDescLength = 32;
            const SupportedResolution resolution = { Vec2i(arrSupportedScreenFormats[i].nWidth, arrSupportedScreenFormats[i].nHeight), new char[maxResolutionDescLength] };
            m_arrSupportedResolutionList.push_back(resolution);
            sprintf_s(m_arrSupportedResolutionList.back().GetResolutionDesc(), maxResolutionDescLength, "%dx%d", arrSupportedScreenFormats[i].nWidth, arrSupportedScreenFormats[i].nHeight);
        }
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
    for (unsigned int i = 0; i < m_arrSupportedRefreshRateList.size(); i++)
    {
        delete[] m_arrSupportedRefreshRateList[i].GetRefreshRateDesc();
    }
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
            const unsigned int maxRefreshRateDescLength = 4;
            const SupportedRefreshRate refreshRate = { arrSupportedScreenFormats[i].nRefreshRate, new char[maxRefreshRateDescLength] };
            m_arrSupportedRefreshRateList.push_back(refreshRate);
            sprintf_s(m_arrSupportedRefreshRateList.back().GetRefreshRateDesc(), maxRefreshRateDescLength, "%d", arrSupportedScreenFormats[i].nRefreshRate);
        }
    }
}
