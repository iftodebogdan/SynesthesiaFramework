#pragma once

#include <string>

namespace SynesthesiaFramework
{
    // Letters, digits and symbols follow the user's keyboard layout. The keys of the number
    // pad count as the keys that do the same, depending on Num Lock.
    enum class Key
    {
        A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
        Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
        F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,

        Left, Right, Up, Down,
        Home, End, PageUp, PageDown,
        Insert, Delete, Backspace,
        Enter, Tab, Space, Escape,

        LeftShift, RightShift,
        LeftCtrl, RightCtrl,
        LeftAlt, RightAlt,      // AltGr is the right one
        LeftSuper, RightSuper,  // The Windows key, or Cmd on a Mac

        CapsLock, NumLock, ScrollLock, PrintScreen, Pause,
        Minus, Equals, LeftBracket, RightBracket, Backslash, Semicolon, Apostrophe, Grave, Comma, Period, Slash,

        Count
    };

    enum class MouseButton
    {
        Left, Right, Middle, X1, X2,

        Count
    };

    // What the user is doing with the keyboard and the mouse in this frame. The framework
    // updates it before updating the app. Everything is released when the window loses the focus.
    class Input
    {
    public:
        static bool IsDown(const Key key) { return ms_arrKeys[(int)key]; }
        static bool IsDown(const MouseButton button) { return ms_arrMouseButtons[(int)button]; }
        static bool IsAnythingDown();

        // Where the cursor is, in pixels from the top left corner of the window's client area.
        // Stays the same while the mouse is captured.
        static void GetMousePosition(float& x, float& y) { x = ms_fMouseX; y = ms_fMouseY; }

        // How far the mouse has moved since the last frame, in pixels, while it is captured
        // (AppWindow::CaptureMouse()), and zero otherwise
        static void GetMouseMovement(float& x, float& y) { x = ms_fMouseMovementX; y = ms_fMouseMovementY; }

        // How far the wheel has turned since the last frame, in notches. Positive is away from the user.
        static float GetMouseWheel() { return ms_fMouseWheel; }

        // What was typed since the last frame, in UTF-8. Needs AppWindow::EnableTextInput().
        static const std::string& GetText() { return ms_szText; }

    private:
        static void NewFrame();
        static void ReleaseAll();

        static bool ms_arrKeys[(int)Key::Count];
        static bool ms_arrMouseButtons[(int)MouseButton::Count];
        static float ms_fMouseX;
        static float ms_fMouseY;
        static float ms_fMouseMovementX;
        static float ms_fMouseMovementY;
        static float ms_fMouseWheel;
        static std::string ms_szText;

        friend class AppWindow;
    };
}
