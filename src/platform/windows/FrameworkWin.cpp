#include "stdafx.h"

#include <SynesthesiaCore/app/FrameworkResource.h>

#include <SynesthesiaCore/app/App.h>
#include "FrameworkWin.h"
#include <SynesthesiaCore/app/Time.h>
using namespace SynesthesiaCore;

#include <stdio.h>
#include <time.h>
using namespace std;

namespace SynesthesiaCore
{
    LRESULT CALLBACK WndProc_wrapper(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        return ((FrameworkWin*)FrameworkWin::m_pInstance)->WndProc(hWnd, message, wParam, lParam);
    }

    INT_PTR CALLBACK About_wrapper(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
        return ((FrameworkWin*)FrameworkWin::m_pInstance)->About(hDlg, message, wParam, lParam);
    }

    // The linker records in the executable's header the time at which it produced the file
    static string GetBuildTimestamp()
    {
        const BYTE* const pBase = (const BYTE*)GetModuleHandle(NULL);
        const IMAGE_NT_HEADERS* const pHeaders = (const IMAGE_NT_HEADERS*)(pBase + ((const IMAGE_DOS_HEADER*)pBase)->e_lfanew);

        const time_t linkTime = pHeaders->FileHeader.TimeDateStamp;
        tm localTime;
        char szTimestamp[32] = "";
        if (localtime_s(&localTime, &linkTime) == 0)
            strftime(szTimestamp, sizeof(szTimestamp), "%b %d %Y %H:%M:%S", &localTime);

        return szTimestamp;
    }
}

FrameworkWin::FrameworkWin(HINSTANCE hInstance)
    : m_hInstance(hInstance)
    , m_hWnd(NULL)
    , m_hAccelTable(NULL)
    , m_bConsoleOpen(false)
{
    LoadString(m_hInstance, IDC_FRAMEWORK, m_szWindowClass, MAX_LOADSTRING);
}

void* FrameworkWin::OpenMainWindow()
{
    char szTitle[MAX_LOADSTRING];
    LoadString(m_hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    m_szTitle = szTitle;
    if (StartupSettings::ShowBuildInfo)
        m_szTitle += string(" (") + _CONFIGURATION + "|" + _PLATFORM + " - " + GetBuildTimestamp() + ")";

    MyRegisterClass(m_hInstance);
    m_hAccelTable = LoadAccelerators(m_hInstance, MAKEINTRESOURCE(IDC_FRAMEWORK));

    m_hWnd = CreateWindow(m_szWindowClass, m_szTitle.c_str(), WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, m_hInstance, NULL);

    return m_hWnd;
}

void FrameworkWin::ShowMainWindow()
{
    OnSwitchToWindowedMode();
    BringWindowToTop(m_hWnd);
    SetFocus(m_hWnd);
    SetActiveWindow(m_hWnd);
    SetForegroundWindow(m_hWnd);
}

void FrameworkWin::CloseMainWindow()
{
    DestroyWindow(m_hWnd);
}

void FrameworkWin::ProcessMessages()
{
    m_nMouseMovementX = 0;
    m_nMouseMovementY = 0;

    const DWORD startTime = GetTickCount();
    if (m_bMouseCaptured)
        ReadRawInput();

    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
    {
        HandleMessage(msg);

        // A fast mouse sends moves quicker than they can be processed here, which would hold up
        // the frame for as long as the mouse is moving. So the first one that arrived after the frame
        // began ends the loop. Older ones do not, or messages would pile up when the frame rate is low.
        const bool bMouseMove = msg.message == WM_MOUSEMOVE || msg.message == WM_NCMOUSEMOVE || msg.message == WM_INPUT;
        if (bMouseMove && (LONG)(msg.time - startTime) >= 0)
            break;

        // Clicks over Remote Desktop can be shorter than a frame. The button's
        // state is read once per frame, so the release has to wait for the next one.
        if (msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN ||
            msg.message == WM_MBUTTONDOWN || msg.message == WM_XBUTTONDOWN)
            break;
    }
}

void FrameworkWin::HandleMessage(MSG& msg)
{
    if (!TranslateAccelerator(msg.hwnd, m_hAccelTable, &msg))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    if (m_bAppReady)
        AppMain->GetInputManager()->HandleMessage(msg);

    if (msg.message == WM_QUIT)
    {
        m_nExitCode = (int)msg.wParam;
        m_bQuit = true;
    }
}

void FrameworkWin::OpenConsole()
{
    m_bConsoleOpen = AllocConsole() != FALSE;
    if (m_bConsoleOpen)
    {
        FILE* stream = nullptr;
        freopen_s(&stream, "CONOUT$", "w", stdout);
        freopen_s(&stream, "CONIN$", "r", stdin);
    }
}

void FrameworkWin::CloseConsole()
{
    if (!m_bConsoleOpen)
        return;

    // Writing to a closed stream would end the process
    FILE* stream = nullptr;
    freopen_s(&stream, "NUL", "w", stdout);
    freopen_s(&stream, "NUL", "r", stdin);
    FreeConsole();
    m_bConsoleOpen = false;
}

void FrameworkWin::KeepDisplayAwake(const bool bEnable)
{
    SetThreadExecutionState(bEnable ? (ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED) : ES_CONTINUOUS);
}

void FrameworkWin::ShowError(const char* const szMessage)
{
    MessageBox(m_hWnd, szMessage, "Error", MB_OK | MB_ICONERROR | MB_SYSTEMMODAL | MB_SETFOREGROUND);
}

//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM FrameworkWin::MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEX wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc_wrapper;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_FRAMEWORK));
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = m_szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassEx(&wcex);
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE:  Processes messages for the main window.
//
//  WM_COMMAND  - process the keyboard shortcuts
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK FrameworkWin::WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    int wmId, wmEvent;
    PAINTSTRUCT ps;
    HDC hdc;

    RECT rc;
    GetClientRect(hWnd, &rc);

    switch (message)
    {
    case WM_COMMAND:
        wmId = LOWORD(wParam);
        wmEvent = HIWORD(wParam);
        switch (wmId)
        {
        case IDM_ABOUT:
            DialogBox(m_hInstance, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About_wrapper);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
        break;
    case WM_PAINT:
        hdc = BeginPaint(hWnd, &ps);
        EndPaint(hWnd, &ps);
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_KILLFOCUS:
    case WM_SETFOCUS:
    case WM_ACTIVATE:
    {
        bool bOutOfFocus = (message == WM_KILLFOCUS || (message == WM_ACTIVATE && LOWORD(wParam) == WA_INACTIVE));
#if !defined(_DEBUG) && !defined(_PROFILE)
        PauseRendering(bOutOfFocus);
#endif
        if (bOutOfFocus)
            CaptureMouse(false);
        if (IsFullscreen() && bOutOfFocus)
            OnSetWindowedCursor();
        else if (IsFullscreen() && !bOutOfFocus)
            OnSetFullscreenCursor();

        // Pass focus messages to input handler so that it resets input state
        if (AppMain && AppMain->GetInputManager())
        {
            MSG msg; memset(&msg, 0, sizeof(msg));
            msg.hwnd = hWnd;
            msg.message = message;
            msg.wParam = wParam;
            msg.lParam = lParam;
            AppMain->GetInputManager()->HandleMessage(msg);
        }

        break;
    }
    case WM_INPUT:
        HandleRawInput((HRAWINPUT)lParam);
        return DefWindowProc(hWnd, message, wParam, lParam);
    //case WM_NCACTIVATE:   // Causes a focus issue with the assert dialog
    case WM_MOUSEACTIVATE:
    case WM_ACTIVATEAPP:
        if (IsCursorHidden())
            ShowCursor(true);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Message handler for about box.
INT_PTR CALLBACK FrameworkWin::About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

void FrameworkWin::ShowCursor(const bool bShow)
{
    //if (IsFullscreen() && bShow)
    //    return;

    // Loop until counter is reset
    while((::ShowCursor(bShow) < 0) == bShow);
}

bool FrameworkWin::IsCursorHidden()
{
    CURSORINFO ci;
    ci.cbSize = sizeof(CURSORINFO);
    ::GetCursorInfo(&ci);
    return ci.flags != CURSOR_SHOWING;
}

void FrameworkWin::SetCursorAtPos(const int x, const int y)
{
    ::SetCursorPos(x, y);
}

void FrameworkWin::CaptureMouse(const bool bCapture)
{
    if (bCapture == m_bMouseCaptured)
        return;

    // Leave no old input behind in the message queue
    if (!bCapture)
        ReadRawInput();

    const USHORT genericDesktopPage = 1, mouseUsage = 2;
    const RAWINPUTDEVICE device = { genericDesktopPage, mouseUsage, bCapture ? 0u : (DWORD)RIDEV_REMOVE, bCapture ? m_hWnd : NULL };
    RegisterRawInputDevices(&device, 1, sizeof(device));

    m_bMouseCaptured = bCapture;
    m_nMouseMovementX = 0;
    m_nMouseMovementY = 0;
    m_bHasLastMousePos = false;
    m_bCursorLocked = false;

    if (bCapture)
    {
        GetCursorPos(&m_tCapturePos);
        SetCapture(m_hWnd);
        ShowCursor(false);
    }
    else
    {
        ReleaseCapture();
        if (IsFullscreen())
            OnSetFullscreenCursor();
        else
            OnSetWindowedCursor();
    }
}

void FrameworkWin::ReadRawInput()
{
    // Takes everything out of the message queue at once, because a fast
    // mouse can send WM_INPUT quicker than PeekMessage() returns it
    ULONGLONG buffer[512];
    for (;;)
    {
        UINT size = sizeof(buffer);
        const UINT count = GetRawInputBuffer((RAWINPUT*)buffer, &size, sizeof(RAWINPUTHEADER));
        if (count == 0 || count == (UINT)-1)
            return;

        const BYTE* pInput = (const BYTE*)buffer;
        for (UINT i = 0; i < count; i++)
        {
            // 32-bit programs also get the larger header of 64-bit Windows,
            // so the mouse data is found from the end
            const RAWINPUTHEADER& header = *(const RAWINPUTHEADER*)pInput;
            if (header.dwType == RIM_TYPEMOUSE)
                HandleRawMouse(*(const RAWMOUSE*)(pInput + header.dwSize - sizeof(RAWMOUSE)));
            pInput += (header.dwSize + 7) & ~7u;
        }
    }
}

void FrameworkWin::HandleRawInput(HRAWINPUT hRawInput)
{
    RAWINPUT input;
    UINT size = sizeof(input);
    if (GetRawInputData(hRawInput, RID_INPUT, &input, &size, sizeof(RAWINPUTHEADER)) != (UINT)-1 &&
        input.header.dwType == RIM_TYPEMOUSE)
        HandleRawMouse(input.data.mouse);
}

void FrameworkWin::HandleRawMouse(const RAWMOUSE& mouse)
{
    if (!m_bMouseCaptured || (mouse.lLastX == 0 && mouse.lLastY == 0))
        return;

    if (mouse.usFlags & MOUSE_MOVE_ABSOLUTE)
    {
        // Remote Desktop and virtual machines send positions. Moving the cursor would
        // not move the mouse at the other end, so the cursor is left alone.
        const bool bVirtualDesktop = (mouse.usFlags & MOUSE_VIRTUAL_DESKTOP) != 0;
        const POINT pos = {
            MulDiv(mouse.lLastX, GetSystemMetrics(bVirtualDesktop ? SM_CXVIRTUALSCREEN : SM_CXSCREEN), 65535),
            MulDiv(mouse.lLastY, GetSystemMetrics(bVirtualDesktop ? SM_CYVIRTUALSCREEN : SM_CYSCREEN), 65535)
        };
        if (m_bHasLastMousePos)
        {
            m_nMouseMovementX += pos.x - m_tLastMousePos.x;
            m_nMouseMovementY += pos.y - m_tLastMousePos.y;
        }
        m_tLastMousePos = pos;
        m_bHasLastMousePos = true;
    }
    else
    {
        m_nMouseMovementX += mouse.lLastX;
        m_nMouseMovementY += mouse.lLastY;

        if (!m_bCursorLocked)
        {
            const RECT rc = { m_tCapturePos.x, m_tCapturePos.y, m_tCapturePos.x + 1, m_tCapturePos.y + 1 };
            m_bCursorLocked = ClipCursor(&rc) != FALSE;
        }
    }
}

void FrameworkWin::GetClientArea(int& left, int& top, int& right, int& bottom)
{
    RECT rc;
    ::GetClientRect(m_hWnd, &rc);
    left    = rc.left;
    top     = rc.top;
    right   = rc.right;
    bottom  = rc.bottom;
}

void FrameworkWin::GetWindowArea(int& left, int& top, int& right, int& bottom)
{
    RECT rc;
    ::GetWindowRect(m_hWnd, &rc);
    left    = rc.left;
    top     = rc.top;
    right   = rc.right;
    bottom  = rc.bottom;
}

void FrameworkWin::OnSwitchToFullscreenMode()
{
    Framework::OnSwitchToFullscreenMode();

    OutputDebugString("[FrameworkWin] Setting fullscreen mode window style\n");
    SetWindowLongPtr(m_hWnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    OnSetFullscreenCursor();
}

void FrameworkWin::OnSwitchToWindowedMode()
{
    Framework::OnSwitchToWindowedMode();

    OutputDebugString("[FrameworkWin] Setting windowed mode window style\n");
    SetWindowLongPtr(m_hWnd, GWL_STYLE, WS_VISIBLE | WS_CLIPSIBLINGS | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_GROUP | WS_TABSTOP);
    ShowWindow(m_hWnd, SW_SHOWMAXIMIZED);
    SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    OnSetWindowedCursor();
}

void FrameworkWin::OnSwitchToBorderlessWindowedMode()
{
    Framework::OnSwitchToBorderlessWindowedMode();

    OutputDebugString("[FrameworkWin] Setting windowed mode window style\n");
    SetWindowLongPtr(m_hWnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    ShowWindow(m_hWnd, SW_SHOWMAXIMIZED);
    SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    OnSetWindowedCursor();
}

void FrameworkWin::OnSetFullscreenCursor()
{
    const POINT pt = { 0, 0 };
    MONITORINFO mi = { sizeof(MONITORINFO) };
    GetMonitorInfo(MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY), &mi);

    ShowCursor(true);
    ClipCursor(&mi.rcMonitor);
}

void FrameworkWin::OnSetWindowedCursor()
{
    ShowCursor(true);
    ClipCursor(NULL);
}
