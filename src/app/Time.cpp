/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   Time.cpp
 *      Author: Bogdan Iftode
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
=============================================================================*/

#include "stdafx.h"

#include <chrono>

#include <SynesthesiaCore/app/Time.h>

namespace SynesthesiaCore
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
        ms_fRealDeltaTime = std::chrono::duration<float>(tNow - tPrevFrame).count();
        ms_fDeltaTime = bPaused ? 0.f : ms_fRealDeltaTime;
        tPrevFrame = tNow;
    }
}
