#ifndef FRAMEWORK_WIN_H_
#define FRAMEWORK_WIN_H_

#include <SynesthesiaCore/app/Framework.h>

#define MAX_LOADSTRING 100

namespace SynesthesiaCore
{
    class FrameworkWin : public Framework
    {
    public:
        FrameworkWin() {};
        ~FrameworkWin() {};

        void Init(HINSTANCE& hInstance, int& nCmdShow);
        int Run();

        void ShowCursor(const bool bShow);
        bool IsCursorHidden();
        void SetCursorAtPos(const int x, const int y);
        void GetClientArea(int& left, int& top, int& right, int& bottom);
        void GetWindowArea(int& left, int& top, int& right, int& bottom);

        void Sleep(const unsigned int miliseconds);

        void OnSwitchToFullscreenMode();
        void OnSwitchToWindowedMode();
        void OnSwitchToBorderlessWindowedMode();

    private:
        // Windows specific stuff
        ATOM                MyRegisterClass(HINSTANCE hInstance);
        BOOL                InitInstance(HINSTANCE hInstance, int nCmdShow);
        LRESULT CALLBACK    WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
        INT_PTR CALLBACK    About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);

        HINSTANCE   m_hInstance;
        TCHAR       m_szWindowClass[MAX_LOADSTRING];
        HWND        m_hWnd;
        int         m_nCmdShow;

        void OnSetFullscreenCursor();
        void OnSetWindowedCursor();

        // Error handling
        void ErrorExit(LPTSTR lpszFunction);

        friend LRESULT CALLBACK WndProc_wrapper(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
        friend INT_PTR CALLBACK About_wrapper(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
    };
}

#endif // FRAMEWORK_WIN_H_
