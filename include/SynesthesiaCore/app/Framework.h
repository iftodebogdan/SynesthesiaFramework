#ifndef FRAMEWORK_H_
#define FRAMEWORK_H_

#include <string>

namespace SynesthesiaCore
{
    class Framework
    {
    public:
        Framework()
            : m_bQuit(false)
            , m_bPauseRendering(false)
            , m_bPauseUpdate(false)
            , m_eWindowMode(WM_WINDOWED)
            , m_szTitle("PLACEHOLDER")
        { m_pInstance = this; };
        virtual ~Framework() { m_pInstance = nullptr; };

        virtual int Run() = 0;
        static Framework* const GetInstance() { return m_pInstance; }

        const bool  IsRenderingPaused() const { return m_bPauseRendering; }
        const bool  IsUpdatePaused() const { return m_bPauseUpdate; }

        const bool  IsFullscreen() const { return m_eWindowMode == WM_FULLSCREEN; }
        const bool  IsWindowed() const { return m_eWindowMode == WM_WINDOWED; }
        const bool  IsBorderlessWindow() const { return m_eWindowMode == WM_BORDERLESS; }

        // Low level, platform specific functionality required by the application
        virtual void ShowCursor(const bool bShow) = 0;
        virtual bool IsCursorHidden() = 0;
        virtual void SetCursorAtPos(const int x, const int y) = 0;
        virtual void GetClientArea(int& left, int& top, int& right, int& bottom) = 0;
        virtual void GetWindowArea(int& left, int& top, int& right, int& bottom) = 0;

        virtual void Sleep(const unsigned int miliseconds) = 0;

        virtual void OnSwitchToFullscreenMode() { m_eWindowMode = WM_FULLSCREEN; }
        virtual void OnSwitchToWindowedMode() { m_eWindowMode = WM_WINDOWED; }
        virtual void OnSwitchToBorderlessWindowedMode() { m_eWindowMode = WM_BORDERLESS; }

        void Quit() { m_bQuit = true; }
        const std::string& GetWindowTitle() { return m_szTitle; }

        void PauseRendering(const bool pauseEnable) { m_bPauseRendering = pauseEnable; }
        void PauseUpdate(const bool pauseEnable) { m_bPauseUpdate = pauseEnable; }

    protected:
        // Advances the application's clock, then updates the application
        void UpdateApp();

        enum WindowMode
        {
            WM_WINDOWED,
            WM_BORDERLESS,
            WM_FULLSCREEN,
            WM_MAX
        } m_eWindowMode;

        bool m_bQuit;
        bool m_bPauseRendering; // Pause rendering when not in focus
        bool m_bPauseUpdate;
        std::string m_szTitle;
        static Framework* m_pInstance;
    };
}

#endif // FRAMEWORK_H_
