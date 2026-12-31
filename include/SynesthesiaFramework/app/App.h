#pragma once

#include <mutex>
#include <string>
#include <vector>

#include <gmtl/gmtl.h>

namespace SynesthesiaFramework
{
    class Module;

    struct WindowSettings
    {
        static bool Fullscreen;
        static bool Borderless;
        static int ResolutionIdx;
        static int RefreshRateIdx;
        static bool VSync;
    };

    // What an application passes to the constructor of App. It cannot be changed later
    struct StartupSettings
    {
        const char* WindowTitle = "";
        bool ShowConsole = false;            // Show the loading log. Debug builds keep the console open until exit
        bool KeepDisplayAwake = false;       // Keep the display and the system from going to sleep
        bool ShowBuildInfo = false;          // Add the configuration and build time to the window's title
        bool D3D9HalfPixelCorrection = true; // Direct3D 9 draws like the newer APIs, see Synesthesia3D::RendererSettings
    };

    // An application. It owns the renderer, loads the render resources on multiple threads,
    // applies the window settings and runs the modules.
    class App
    {
    public:
        explicit App(const StartupSettings& settings = {});
        virtual ~App();

        static App* const GetInstance() { return m_pInstance; }

        const StartupSettings& GetStartupSettings() const { return m_tStartupSettings; }

        // Called by the framework
        // Creates the graphics device. Returns an error message, which is empty if it succeeded
        const std::string InitRenderer(void* hWnd);
        bool Init();
        void Release();
        void LoadResources(unsigned int thId, unsigned int thCount);
        // Lists the files that could not be loaded. Empty if there are none
        const std::string GetLoadingError() const;
        void Update(const float fDeltaTime);
        void Draw();

        // The size of the window's client area at the beginning of this frame's update
        const gmtl::Vec2i GetViewportSize() const { return m_vViewportSize; }

        // Its width divided by its height. Also valid for a window without a height
        const float GetAspectRatio() const { return (float)gmtl::Math::Max(m_vViewportSize[0], 1) / (float)gmtl::Math::Max(m_vViewportSize[1], 1); }

        // Whether this frame's update changed the resolution, refresh rate, window mode or vsync
        const bool HasDisplayModeChanged() const { return m_bDisplayModeChanged; }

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

    private:
        void UpdateDisplayMode();
        // The display may be another one after the device was lost
        void UpdateSupportedDisplayModes();

        bool GetSupportedResolutionListImpl(unsigned int idx, const char** out_text);
        bool GetSupportedRefreshRateListImpl(unsigned int idx, const char** out_text);

        void BuildSupportedResolutionList();
        void BuildSupportedRefreshRateList(const gmtl::Vec2i resolution);

        // These pick the highest entry of the list if the preferred one is not in it
        void SelectResolution(const gmtl::Vec2i preferred);
        void SelectRefreshRate(const unsigned int preferred);

        const StartupSettings m_tStartupSettings;

        int m_nLastFrameRes, m_nLastFrameRefreshRate;
        gmtl::Vec2i m_vViewportSize, m_vLastFrameViewport;
        bool m_bLastFrameFullscreen, m_bLastFrameBorderless, m_bLastFrameVSync;
        bool m_bDisplayModeChanged;
        bool m_bDisplayModePending = false;
        bool m_bDeviceLost = false;

        struct SupportedResolution
        {
            gmtl::Vec2i m_vResolution;
            std::string m_szResolutionDesc;

            const gmtl::Vec2i GetResolution() const { return m_vResolution; }
            const char* const GetResolutionDesc() const { return m_szResolutionDesc.c_str(); }
        };
        std::vector<SupportedResolution> m_arrSupportedResolutionList;

        struct SupportedRefreshRate
        {
            unsigned int m_nRefreshRate;
            std::string m_szRefreshRateDesc;

            const unsigned int GetRefreshRate() const { return m_nRefreshRate; }
            const char* const GetRefreshRateDesc() const { return m_szRefreshRateDesc.c_str(); }
        };
        std::vector<SupportedRefreshRate> m_arrSupportedRefreshRateList;

        std::mutex m_tResInitMutex;
        bool m_bAppResourcesLoaded;

        std::vector<Module*> m_arrModules;

        static App* m_pInstance;

        friend class Module;
    };

    // Defined by the client. The framework calls it once at startup and deletes the application at exit.
    App* CreateApp();
}
