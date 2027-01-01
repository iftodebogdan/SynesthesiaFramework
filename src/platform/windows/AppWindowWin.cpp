#include "stdafx.h"

#include <SynesthesiaFramework/app/AppWindow.h>
using namespace SynesthesiaFramework;

#include <algorithm>
#include <crtdbg.h>
#include <stdio.h>
#include <time.h>
#include <windowsx.h>

// The linker records in the executable's header the time at which it produced the file
std::string AppWindow::GetBuildTimestamp()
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

// Windows would turn the messages of a finger into those of a mouse. That takes
// several milliseconds for each tap, and the press only arrives when the finger is lifted.
bool AppWindow::HandleTouch(const tagMSG& msg)
{
    if (msg.message != WM_POINTERDOWN && msg.message != WM_POINTERUPDATE && msg.message != WM_POINTERUP)
        return false;

    POINTER_INPUT_TYPE type;
    if (!GetPointerType(GET_POINTERID_WPARAM(msg.wParam), &type) || type != PT_TOUCH)
        return false;

    if (IS_POINTER_PRIMARY_WPARAM(msg.wParam))
    {
        POINT position = { GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam) };
        ScreenToClient(msg.hwnd, &position);
        OnTouch((float)position.x, (float)position.y, IS_POINTER_INCONTACT_WPARAM(msg.wParam));
    }

    return true;
}

void AppWindow::PumpWindowMessages()
{
    const DWORD startTime = GetTickCount();

    // The ANSI versions of these functions would lose typed characters
    MSG msg;
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
    {
        if (HandleTouch(msg))
            continue;

        TranslateMessage(&msg);
        DispatchMessageW(&msg);

        // A fast mouse sends moves quicker than they can be processed here, which would hold up
        // the frame for as long as the mouse is moving. So the first one that arrived after the frame
        // began ends the loop. Older ones do not, or messages would pile up when the frame rate is low.
        const bool bMouseMove = msg.message == WM_MOUSEMOVE || msg.message == WM_NCMOUSEMOVE;
        if (bMouseMove && (LONG)(msg.time - startTime) >= 0)
            break;
    }
}

bool AppWindow::IsAnyKeyHeld()
{
    BYTE arrKeys[256];
    if (!GetKeyboardState(arrKeys))
        return true;

    // The codes before this one are mouse buttons
    return std::any_of(arrKeys + VK_BACK, std::end(arrKeys), [](const BYTE key) { return (key & 0x80) != 0; });
}

void AppWindow::DisableDialogs()
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    for (const int type : { _CRT_ERROR, _CRT_ASSERT })
    {
        _CrtSetReportMode(type, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
    }
}

void AppWindow::OpenConsole()
{
    m_bConsoleOpen = AllocConsole() != FALSE;
    if (m_bConsoleOpen)
    {
        FILE* stream = nullptr;
        freopen_s(&stream, "CONOUT$", "w", stdout);
        freopen_s(&stream, "CONIN$", "r", stdin);
    }
}

void AppWindow::CloseConsole()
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
