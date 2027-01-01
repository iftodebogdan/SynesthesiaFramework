#include "stdafx.h"

#include <chrono>

#include <SynesthesiaFramework/app/CommandLine.h>
#include <SynesthesiaFramework/app/Time.h>

namespace SynesthesiaFramework
{
    typedef std::chrono::steady_clock Clock;

    static const Clock::time_point s_tStart = Clock::now();

    float Time::ms_fDeltaTime = 0.f;
    float Time::ms_fRealDeltaTime = 0.f;

    double Time::GetTimeSinceStart()
    {
        return std::chrono::duration<double>(Clock::now() - s_tStart).count();
    }

    unsigned long long Time::GetTicks()
    {
        return (unsigned long long)std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - s_tStart).count();
    }

    void Time::NewFrame(const bool bPaused)
    {
        static Clock::time_point tPrevFrame = Clock::now();

        const Clock::time_point tNow = Clock::now();
        ms_fRealDeltaTime = CommandLine::IsDeterministic() ? 1.f / 60.f : std::chrono::duration<float>(tNow - tPrevFrame).count();
        ms_fDeltaTime = bPaused ? 0.f : ms_fRealDeltaTime;
        tPrevFrame = tNow;
    }
}
