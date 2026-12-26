#pragma once

#include <string>

namespace SynesthesiaCore
{
    class Framework
    {
    public:
        Framework()
            : m_nExitCode(0)
            , m_bQuit(false)
            , m_bAppReady(false)
            , m_bPauseRendering(false)
            , m_bPauseUpdate(false)
            , m_eWindowMode(WM_WINDOWED)
            , m_szTitle("PLACEHOLDER")
        { m_pInstance = this; };
        virtual ~Framework() { m_pInstance = nullptr; };

        // Runs the application from start to exit and returns the exit code
        int Run();

        static Framework* const GetInstance() { return m_pInstance; }

        const bool  IsRenderingPaused() const { return m_bPauseRendering; }
        const bool  IsUpdatePaused() const { return m_bPauseUpdate; }

        const bool  IsFullscreen() const { return m_eWindowMode == WM_FULLSCREEN; }
        const bool  IsWindowed() const { return m_eWindowMode == WM_WINDOWED; }
        const bool  IsBorderlessWindow() const { return m_eWindowMode == WM_BORDERLESS; }

        // While the mouse is captured, the cursor is hidden and GetMouseMovement() returns how far
        // the mouse has moved since the last frame, in pixels. Losing the focus ends the capture.
        virtual void CaptureMouse(const bool bCapture) = 0;
        const bool  IsMouseCaptured() const { return m_bMouseCaptured; }
        void        GetMouseMovement(int& x, int& y) const { x = m_nMouseMovementX; y = m_nMouseMovementY; }

        // Low level, platform specific functionality required by the application
        virtual void ShowCursor(const bool bShow) = 0;
        virtual bool IsCursorHidden() = 0;
        virtual void SetCursorAtPos(const int x, const int y) = 0;
        virtual void GetClientArea(int& left, int& top, int& right, int& bottom) = 0;
        virtual void GetWindowArea(int& left, int& top, int& right, int& bottom) = 0;

        virtual void OnSwitchToFullscreenMode() { m_eWindowMode = WM_FULLSCREEN; }
        virtual void OnSwitchToWindowedMode() { m_eWindowMode = WM_WINDOWED; }
        virtual void OnSwitchToBorderlessWindowedMode() { m_eWindowMode = WM_BORDERLESS; }

        void Quit() { m_bQuit = true; }
        const std::string& GetWindowTitle() { return m_szTitle; }

        void PauseRendering(const bool pauseEnable) { m_bPauseRendering = pauseEnable; }
        void PauseUpdate(const bool pauseEnable) { m_bPauseUpdate = pauseEnable; }

    protected:
        // Creates the main window, hidden, and returns its native handle, or null if that fails
        virtual void* OpenMainWindow() = 0;
        virtual void ShowMainWindow() = 0;
        virtual void CloseMainWindow() = 0;

        // Handles the messages that have arrived since the last call and passes them to the
        // application's input manager. Sets m_bQuit and m_nExitCode when asked to quit.
        virtual void ProcessMessages() = 0;

        // The console that shows the loading log. Closing it does nothing if it isn't open.
        virtual void OpenConsole() = 0;
        virtual void CloseConsole() = 0;

        virtual void KeepDisplayAwake(const bool bEnable) = 0;
        virtual void ShowError(const char* const szMessage) = 0;

        enum WindowMode
        {
            WM_WINDOWED,
            WM_BORDERLESS,
            WM_FULLSCREEN,
            WM_MAX
        } m_eWindowMode;

        int m_nExitCode;
        bool m_bQuit;
        bool m_bAppReady;       // All resources are loaded
        bool m_bPauseRendering; // Pause rendering when not in focus
        bool m_bPauseUpdate;
        bool m_bMouseCaptured = false;
        int m_nMouseMovementX = 0;
        int m_nMouseMovementY = 0;
        std::string m_szTitle;
        static Framework* m_pInstance;

    private:
        // Advances the application's clock, then updates the application
        void UpdateApp();
    };
}
