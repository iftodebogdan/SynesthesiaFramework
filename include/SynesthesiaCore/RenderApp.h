/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   RenderApp.h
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

#ifndef RENDER_APP_H_
#define RENDER_APP_H_

#include <mutex>
#include <vector>

#include <gmtl/gmtl.h>

#include <SynesthesiaCore/App.h>

namespace SynesthesiaCore
{
    struct WindowSettings
    {
        static bool Fullscreen;
        static bool Borderless;
        static int ResolutionIdx;
        static int RefreshRateIdx;
        static bool VSync;
    };

    // An application that renders with the engine. It owns the renderer, loads the render
    // resources on multiple threads and applies the window settings.
    class RenderApp : public App
    {
    public:
        IMPLEMENT_APP(RenderApp)

        const bool IsUIInFocus() const { return m_bUIHasFocus; }

        // Callbacks for dropdown artist parameters, where 'data' is the application
        static bool GetSupportedResolutionList(void* data, unsigned int idx, const char** out_text);
        static bool GetSupportedRefreshRateList(void* data, unsigned int idx, const char** out_text);

    protected:
        // The renderer exists, but no resources are loaded yet
        virtual bool OnInit() { return true; }
        // Called on a loading thread, after the render resources
        virtual void OnLoadResources() {}
        virtual void OnUpdate(const float fDeltaTime) = 0;
        virtual void OnDraw() = 0;
        // The renderer and the render resources still exist
        virtual void OnRelease() {}

        // Optional hooks for a user interface, each called right after its counterpart above,
        // except for OnShutdownUI(), which comes before OnRelease()
        virtual void OnInitUI(gainput::InputManager& /*inputManager*/) {}
        virtual void OnLoadUI() {}
        virtual void OnShutdownUI() {}

        // Called before OnUpdate(). Returns true if the UI has captured the user's input.
        virtual const bool OnUpdateUIInput() { return false; }

        // Called around OnDraw(), inside the renderer's frame
        virtual void OnBeginFrame() {}
        virtual void OnEndFrame() {}

        // The resolution, refresh rate, window mode or vsync has changed
        virtual void OnDisplayModeChanged() {}

        // The size of the window's client area at the beginning of this frame's update
        const gmtl::Vec2i GetViewportSize() const { return m_vViewportSize; }

    private:
        void UpdateDisplayMode();

        bool GetSupportedResolutionListImpl(unsigned int idx, const char** out_text);
        bool GetSupportedRefreshRateListImpl(unsigned int idx, const char** out_text);

        void BuildSupportedResolutionList();
        void BuildSupportedRefreshRateList(const gmtl::Vec2i resolution);

        int m_nLastFrameRes, m_nLastFrameRefreshRate;
        gmtl::Vec2i m_vViewportSize, m_vLastFrameViewport;
        bool m_bLastFrameFullscreen, m_bLastFrameBorderless, m_bLastFrameVSync;
        bool m_bUIHasFocus;

        struct SupportedResolution
        {
            gmtl::Vec2i m_vResolution;
            char* m_szResolutionDesc;

            gmtl::Vec2i& GetResolution() { return m_vResolution; }
            char*& GetResolutionDesc() { return m_szResolutionDesc; }

            const gmtl::Vec2i GetResolution() const { return m_vResolution; }
            const char* const GetResolutionDesc() const { return m_szResolutionDesc; }
        };
        std::vector<SupportedResolution> m_arrSupportedResolutionList;

        struct SupportedRefreshRate
        {
            unsigned int m_nRefreshRate;
            char* m_szRefreshRateDesc;

            unsigned int& GetRefreshRate() { return m_nRefreshRate; }
            char*& GetRefreshRateDesc() { return m_szRefreshRateDesc; }

            const unsigned int GetRefreshRate() const { return m_nRefreshRate; }
            const char* const GetRefreshRateDesc() const { return m_szRefreshRateDesc; }
        };
        std::vector<SupportedRefreshRate> m_arrSupportedRefreshRateList;

        std::mutex m_tResInitMutex;
        bool m_bAppResourcesLoaded;
    };
}

#endif // RENDER_APP_H_
