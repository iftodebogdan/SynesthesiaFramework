#include "stdafx.h"

#include <algorithm>

#include <SynesthesiaFramework/app/Input.h>

namespace SynesthesiaFramework
{
    bool Input::ms_arrKeys[(int)Key::Count] = {};
    bool Input::ms_arrMouseButtons[(int)MouseButton::Count] = {};
    float Input::ms_fMouseX = 0.f;
    float Input::ms_fMouseY = 0.f;
    float Input::ms_fMouseMovementX = 0.f;
    float Input::ms_fMouseMovementY = 0.f;
    float Input::ms_fMouseWheel = 0.f;
    std::string Input::ms_szText;

    bool Input::IsAnythingDown()
    {
        const auto isDown = [](const bool bDown) { return bDown; };
        return std::any_of(std::begin(ms_arrKeys), std::end(ms_arrKeys), isDown) ||
            std::any_of(std::begin(ms_arrMouseButtons), std::end(ms_arrMouseButtons), isDown);
    }

    void Input::NewFrame()
    {
        ms_fMouseMovementX = 0.f;
        ms_fMouseMovementY = 0.f;
        ms_fMouseWheel = 0.f;
        ms_szText.clear();
    }

    void Input::ReleaseAll()
    {
        std::fill(std::begin(ms_arrKeys), std::end(ms_arrKeys), false);
        std::fill(std::begin(ms_arrMouseButtons), std::end(ms_arrMouseButtons), false);
    }
}
