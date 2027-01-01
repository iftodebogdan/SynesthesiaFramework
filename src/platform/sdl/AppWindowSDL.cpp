#include "stdafx.h"

#include <SDL3/SDL.h>

#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/app/CommandLine.h>
#include <SynesthesiaFramework/app/Input.h>
using namespace SynesthesiaFramework;

static Key ToKey(const SDL_Keycode keycode)
{
    if (keycode >= SDLK_A && keycode <= SDLK_Z)
        return (Key)((int)Key::A + (keycode - SDLK_A));
    if (keycode >= SDLK_0 && keycode <= SDLK_9)
        return (Key)((int)Key::Num0 + (keycode - SDLK_0));
    if (keycode >= SDLK_F1 && keycode <= SDLK_F12)
        return (Key)((int)Key::F1 + (keycode - SDLK_F1));

    switch (keycode)
    {
    case SDLK_LEFT:         return Key::Left;
    case SDLK_RIGHT:        return Key::Right;
    case SDLK_UP:           return Key::Up;
    case SDLK_DOWN:         return Key::Down;
    case SDLK_HOME:         return Key::Home;
    case SDLK_END:          return Key::End;
    case SDLK_PAGEUP:       return Key::PageUp;
    case SDLK_PAGEDOWN:     return Key::PageDown;
    case SDLK_INSERT:       return Key::Insert;
    case SDLK_DELETE:       return Key::Delete;
    case SDLK_BACKSPACE:    return Key::Backspace;
    case SDLK_RETURN:       return Key::Enter;
    case SDLK_TAB:          return Key::Tab;
    case SDLK_SPACE:        return Key::Space;
    case SDLK_ESCAPE:       return Key::Escape;
    case SDLK_LSHIFT:       return Key::LeftShift;
    case SDLK_RSHIFT:       return Key::RightShift;
    case SDLK_LCTRL:        return Key::LeftCtrl;
    case SDLK_RCTRL:        return Key::RightCtrl;
    case SDLK_LALT:         return Key::LeftAlt;
    case SDLK_RALT:
    case SDLK_MODE:         return Key::RightAlt;
    case SDLK_LGUI:         return Key::LeftSuper;
    case SDLK_RGUI:         return Key::RightSuper;
    case SDLK_CAPSLOCK:     return Key::CapsLock;
    case SDLK_NUMLOCKCLEAR: return Key::NumLock;
    case SDLK_SCROLLLOCK:   return Key::ScrollLock;
    case SDLK_PRINTSCREEN:  return Key::PrintScreen;
    case SDLK_PAUSE:        return Key::Pause;
    case SDLK_MINUS:        return Key::Minus;
    case SDLK_EQUALS:       return Key::Equals;
    case SDLK_LEFTBRACKET:  return Key::LeftBracket;
    case SDLK_RIGHTBRACKET: return Key::RightBracket;
    case SDLK_BACKSLASH:    return Key::Backslash;
    case SDLK_SEMICOLON:    return Key::Semicolon;
    case SDLK_APOSTROPHE:   return Key::Apostrophe;
    case SDLK_GRAVE:        return Key::Grave;
    case SDLK_COMMA:        return Key::Comma;
    case SDLK_PERIOD:       return Key::Period;
    case SDLK_SLASH:        return Key::Slash;
    default:                return Key::Count;
    }
}

static MouseButton ToMouseButton(const Uint8 button)
{
    switch (button)
    {
    case SDL_BUTTON_LEFT:   return MouseButton::Left;
    case SDL_BUTTON_RIGHT:  return MouseButton::Right;
    case SDL_BUTTON_MIDDLE: return MouseButton::Middle;
    case SDL_BUTTON_X1:     return MouseButton::X1;
    case SDL_BUTTON_X2:     return MouseButton::X2;
    default:                return MouseButton::Count;
    }
}

void* AppWindow::OpenMainWindow()
{
    // Let the click that activates the window through
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
    // Do not raise the resolution of the system's timer, or the
    // main loop would run up to 15 times as often without the focus
    SDL_SetHint(SDL_HINT_TIMER_RESOLUTION, "0");
    // SDL's default, plus the number pad's keys as the keys that do the same
    SDL_SetHint(SDL_HINT_KEYCODE_OPTIONS, "french_numbers,latin_letters,hide_numpad");

    // PumpWindowMessages() does it
    SDL_SetHint(SDL_HINT_WINDOWS_ENABLE_MESSAGELOOP, "0");

    if (!SDL_Init(SDL_INIT_VIDEO))
        return nullptr;

    // Unattended, it stays this small, and software renderers are slow
    const int width = CommandLine::IsUnattended() ? 960 : 1280;
    const int height = CommandLine::IsUnattended() ? 540 : 720;
    m_pWindow = SDL_CreateWindow(m_szTitle.c_str(), width, height, SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE);
    if (!m_pWindow)
        return nullptr;

    return SDL_GetPointerProperty(SDL_GetWindowProperties(m_pWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
}

void AppWindow::ShowMainWindow()
{
    SDL_MaximizeWindow(m_pWindow);
    SDL_ShowWindow(m_pWindow);
    SDL_RaiseWindow(m_pWindow);
}

void AppWindow::CloseMainWindow()
{
    SDL_DestroyWindow(m_pWindow);
    m_pWindow = nullptr;
    SDL_Quit();
}

void AppWindow::ProcessMessages()
{
    PumpWindowMessages();

    // SDL does not notice that the window has lost the focus if it is back before
    // the frame ends, and then keys that were released in between would stay down
    if (!IsAnyKeyHeld())
        SDL_ResetKeyboard();

    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        HandleEvent(event);

        // Clicks over Remote Desktop can be shorter than a frame. The state of the keys and
        // buttons is read once per frame, so the release has to wait for the next one.
        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat))
            break;
    }
}

void AppWindow::HandleEvent(const SDL_Event& event)
{
    switch (event.type)
    {
    case SDL_EVENT_QUIT:
        Quit();
        break;

    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        PauseRendering(false);
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
#if !defined(_DEBUG) && !defined(_PROFILE)
        PauseRendering(true);
#endif
        CaptureMouse(false);
        Input::ReleaseAll();
        break;

    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
    {
        // Num Lock or another keyboard layout can change what a key
        // stands for while it is down, so remember what was pressed
        static Key arrPressedKeys[SDL_SCANCODE_COUNT];
        if (event.key.down && !event.key.repeat)
            arrPressedKeys[event.key.scancode] = ToKey(event.key.key);

        const Key key = arrPressedKeys[event.key.scancode];
        if (key != Key::Count)
            Input::ms_arrKeys[(int)key] = event.key.down;
        break;
    }
    case SDL_EVENT_TEXT_INPUT:
        Input::ms_szText += event.text.text;
        break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
    {
        const MouseButton button = ToMouseButton(event.button.button);
        if (button != MouseButton::Count)
            Input::ms_arrMouseButtons[(int)button] = event.button.down;
        m_bTouch = event.button.which == SDL_TOUCH_MOUSEID;
        OnMouseMove(event.button.x, event.button.y);
        break;
    }
    case SDL_EVENT_MOUSE_MOTION:
        OnMouseMove(event.motion.x, event.motion.y);
        if (m_bSkipMouseMovement)
            m_bSkipMouseMovement = false;
        else if (m_bMouseCaptured)
        {
            Input::ms_fMouseMovementX += event.motion.xrel;
            Input::ms_fMouseMovementY += event.motion.yrel;
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        Input::ms_fMouseWheel += event.wheel.y;
        break;
    }
}

void AppWindow::OnMouseMove(const float x, const float y)
{
    if (m_bMouseCaptured)
        return;

    const float pixelDensity = SDL_GetWindowPixelDensity(m_pWindow);
    Input::ms_fMouseX = x * pixelDensity;
    Input::ms_fMouseY = y * pixelDensity;
}

// Sends the same events as SDL does for a finger
void AppWindow::OnTouch(const float x, const float y, const bool bDown)
{
    SDL_Event event = {};
    if (bDown == m_bFingerDown)
    {
        event.type = SDL_EVENT_MOUSE_MOTION;
        event.motion.which = SDL_TOUCH_MOUSEID;
        event.motion.x = x;
        event.motion.y = y;
        event.motion.xrel = x - m_fFingerX;
        event.motion.yrel = y - m_fFingerY;
    }
    else
    {
        event.type = bDown ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.which = SDL_TOUCH_MOUSEID;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.down = bDown;
        event.button.x = x;
        event.button.y = y;
    }
    SDL_PushEvent(&event);

    m_bFingerDown = bDown;
    m_fFingerX = x;
    m_fFingerY = y;
}

void AppWindow::CaptureMouse(const bool bCapture)
{
    if (bCapture == m_bMouseCaptured)
        return;
    m_bMouseCaptured = bCapture;

    // A finger has no cursor to hold in place, and turning the relative
    // mode on and off for every tap would hold up the frame
    if (bCapture && !m_bTouch)
    {
        // Over Remote Desktop, the first movement is measured from where the last capture ended
        m_bSkipMouseMovement = true;
        SDL_GetMouseState(&m_fCaptureX, &m_fCaptureY);
        SDL_SetWindowRelativeMouseMode(m_pWindow, true);
    }
    else if (!bCapture && SDL_GetWindowRelativeMouseMode(m_pWindow))
    {
        // SDL puts the cursor where the movement would have taken it,
        // so tell it that the cursor is still where it was at the start
        m_bSkipMouseMovement = false;
        SDL_WarpMouseInWindow(m_pWindow, m_fCaptureX, m_fCaptureY);
        SDL_SetWindowRelativeMouseMode(m_pWindow, false);
    }
}

void AppWindow::EnableTextInput(const bool bEnable)
{
    if (bEnable == SDL_TextInputActive(m_pWindow))
        return;

    if (bEnable)
        SDL_StartTextInput(m_pWindow);
    else
        SDL_StopTextInput(m_pWindow);
}

void AppWindow::KeepDisplayAwake(const bool bEnable)
{
    if (bEnable)
        SDL_DisableScreenSaver();
    else
        SDL_EnableScreenSaver();
}

void AppWindow::ShowError(const char* const szMessage)
{
    if (CommandLine::IsUnattended())
        fprintf(stderr, "Error: %s\n", szMessage);
    else
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", szMessage, nullptr);
}

bool AppWindow::SavePNG(const std::string& szFile, void* const pPixels, const int width, const int height, const bool bRedFirst)
{
    SDL_Surface* const pSource = SDL_CreateSurfaceFrom(width, height, bRedFirst ? SDL_PIXELFORMAT_XBGR8888 : SDL_PIXELFORMAT_XRGB8888, pPixels, width * 4);
    SDL_Surface* const pPicture = SDL_ConvertSurface(pSource, SDL_PIXELFORMAT_RGB24);
    const bool bSaved = pPicture && SDL_SavePNG(pPicture, szFile.c_str());
    SDL_DestroySurface(pPicture);
    SDL_DestroySurface(pSource);

    return bSaved;
}

void AppWindow::ShowCursor(const bool bShow)
{
    if (bShow)
        SDL_ShowCursor();
    else
        SDL_HideCursor();
}

bool AppWindow::IsCursorHidden()
{
    return !SDL_CursorVisible();
}

void AppWindow::SetCursorAtPos(const int x, const int y)
{
    SDL_WarpMouseGlobal((float)x, (float)y);
}

void AppWindow::GetClientArea(int& left, int& top, int& right, int& bottom)
{
    left = 0;
    top = 0;
    SDL_GetWindowSizeInPixels(m_pWindow, &right, &bottom);
}

void AppWindow::GetWindowArea(int& left, int& top, int& right, int& bottom)
{
    int x, y, width, height;
    SDL_GetWindowPosition(m_pWindow, &x, &y);
    SDL_GetWindowSize(m_pWindow, &width, &height);

    int borderLeft, borderTop, borderRight, borderBottom;
    SDL_GetWindowBordersSize(m_pWindow, &borderTop, &borderLeft, &borderBottom, &borderRight);

    left = x - borderLeft;
    top = y - borderTop;
    right = x + width + borderRight;
    bottom = y + height + borderBottom;
}

void AppWindow::OnSwitchToFullscreenMode()
{
    m_eWindowMode = WM_FULLSCREEN;
    SDL_SetWindowFullscreen(m_pWindow, true);
    SDL_SetWindowMouseGrab(m_pWindow, true);
}

void AppWindow::OnSwitchToWindowedMode()
{
    m_eWindowMode = WM_WINDOWED;
    SDL_SetWindowMouseGrab(m_pWindow, false);
    SDL_SetWindowFullscreen(m_pWindow, false);
    SDL_MaximizeWindow(m_pWindow);
}

void AppWindow::OnSwitchToBorderlessWindowedMode()
{
    m_eWindowMode = WM_BORDERLESS;
    SDL_SetWindowMouseGrab(m_pWindow, false);
    SDL_SetWindowFullscreen(m_pWindow, true);
}
