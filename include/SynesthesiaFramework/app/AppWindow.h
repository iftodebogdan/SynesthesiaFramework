#pragma once

#include <string>

struct SDL_Window;
union SDL_Event;
struct tagMSG;

namespace SynesthesiaFramework
{
    // The application's window and its main loop
    class AppWindow
    {
    public:
        AppWindow() { m_pInstance = this; }
        ~AppWindow() { m_pInstance = nullptr; }

        // Runs the application from start to exit and returns the exit code
        int Run();

        static AppWindow* const GetInstance() { return m_pInstance; }

        const bool  IsRenderingPaused() const { return m_bPauseRendering; }
        const bool  IsUpdatePaused() const { return m_bPauseUpdate; }

        const bool  IsFullscreen() const { return m_eWindowMode == WM_FULLSCREEN; }
        const bool  IsWindowed() const { return m_eWindowMode == WM_WINDOWED; }
        const bool  IsBorderlessWindow() const { return m_eWindowMode == WM_BORDERLESS; }

        // While the mouse is captured, the cursor is hidden and Input::GetMouseMovement()
        // returns how far the mouse has moved. Losing the focus ends the capture.
        void        CaptureMouse(const bool bCapture);
        const bool  IsMouseCaptured() const { return m_bMouseCaptured; }

        // Input::GetText() only returns text while this is enabled. On devices
        // without a keyboard, it also shows the one on the screen.
        void        EnableTextInput(const bool bEnable);

        void ShowCursor(const bool bShow);
        bool IsCursorHidden();
        void SetCursorAtPos(const int x, const int y);
        void GetClientArea(int& left, int& top, int& right, int& bottom);
        void GetWindowArea(int& left, int& top, int& right, int& bottom);

        void OnSwitchToFullscreenMode();
        void OnSwitchToWindowedMode();
        void OnSwitchToBorderlessWindowedMode();

        void Quit() { m_bQuit = true; }
        const std::string& GetWindowTitle() { return m_szTitle; }

        void PauseRendering(const bool pauseEnable) { m_bPauseRendering = pauseEnable; }
        void PauseUpdate(const bool pauseEnable) { m_bPauseUpdate = pauseEnable; }

    private:
        // Creates the main window, hidden, and returns its native handle, or null if that fails
        void* OpenMainWindow();
        void ShowMainWindow();
        void CloseMainWindow();

        // Handles what has happened since the last call and passes the user's input to Input
        void ProcessMessages();
        void HandleEvent(const SDL_Event& event);
        void PumpWindowMessages();
        bool HandleTouch(const tagMSG& msg);
        static bool IsAnyKeyHeld();
        void OnMouseMove(const float x, const float y);
        void OnTouch(const float x, const float y, const bool bDown);

        // The console that shows the loading log. Closing it does nothing if it isn't open.
        void OpenConsole();
        void CloseConsole();

        void KeepDisplayAwake(const bool bEnable);
        void ShowError(const char* const szMessage);

        // Failed asserts go to stderr instead
        static void DisableDialogs();

        // Saves the finished picture, before it is presented
        bool SaveScreenshot();
        static bool SavePNG(const std::string& szFile, void* const pPixels, const int width, const int height, const bool bRedFirst);
        static std::string GetBuildTimestamp();

        // Advances the application's clock, then updates the application
        void UpdateApp();

        enum WindowMode
        {
            WM_WINDOWED,
            WM_BORDERLESS,
            WM_FULLSCREEN,
            WM_MAX
        } m_eWindowMode = WM_WINDOWED;

        SDL_Window* m_pWindow = nullptr;
        std::string m_szTitle;
        int m_nExitCode = 0;
        bool m_bQuit = false;
        bool m_bAppReady = false;       // All resources are loaded
        bool m_bPauseRendering = false; // Pause rendering when not in focus
        bool m_bPauseUpdate = false;
        bool m_bConsoleOpen = false;

        bool m_bMouseCaptured = false;
        bool m_bSkipMouseMovement = false;
        bool m_bTouch = false;          // The last click was a finger
        bool m_bFingerDown = false;
        float m_fFingerX = 0.f;
        float m_fFingerY = 0.f;
        float m_fCaptureX = 0.f;        // Where the cursor was when the mouse was captured
        float m_fCaptureY = 0.f;

        static AppWindow* m_pInstance;
    };
}
