#pragma once

#include <SynesthesiaCore/app/Framework.h>

#define MAX_LOADSTRING 100

namespace SynesthesiaCore
{
    class FrameworkWin : public Framework
    {
    public:
        FrameworkWin(HINSTANCE hInstance);

        void ShowCursor(const bool bShow);
        bool IsCursorHidden();
        void SetCursorAtPos(const int x, const int y);
        void GetClientArea(int& left, int& top, int& right, int& bottom);
        void GetWindowArea(int& left, int& top, int& right, int& bottom);
        void CaptureMouse(const bool bCapture) override;

        void OnSwitchToFullscreenMode();
        void OnSwitchToWindowedMode();
        void OnSwitchToBorderlessWindowedMode();

    protected:
        void* OpenMainWindow() override;
        void ShowMainWindow() override;
        void CloseMainWindow() override;
        void ProcessMessages() override;
        void OpenConsole() override;
        void CloseConsole() override;
        void KeepDisplayAwake(const bool bEnable) override;
        void ShowError(const char* const szMessage) override;

    private:
        // Windows specific stuff
        void                HandleMessage(MSG& msg);
        void                ReadRawInput();
        void                HandleRawInput(HRAWINPUT hRawInput);
        void                HandleRawMouse(const RAWMOUSE& mouse);
        ATOM                MyRegisterClass(HINSTANCE hInstance);
        LRESULT CALLBACK    WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
        INT_PTR CALLBACK    About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);

        HINSTANCE   m_hInstance;
        TCHAR       m_szWindowClass[MAX_LOADSTRING];
        HWND        m_hWnd;
        HACCEL      m_hAccelTable;
        bool        m_bConsoleOpen;
        POINT       m_tCapturePos = {};         // Where the cursor was when the mouse was captured
        POINT       m_tLastMousePos = {};       // Only for devices that send positions
        bool        m_bHasLastMousePos = false;
        bool        m_bCursorLocked = false;

        void OnSetFullscreenCursor();
        void OnSetWindowedCursor();

        friend LRESULT CALLBACK WndProc_wrapper(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
        friend INT_PTR CALLBACK About_wrapper(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
    };
}
