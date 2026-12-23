/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   Time.h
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

#ifndef TIME_H_
#define TIME_H_

namespace SynesthesiaCore
{
    // The application's clock. The framework advances it once per frame, before updating the app.
    class Time
    {
    public:
        // The time step of the application, in seconds: zero while updates are paused
        static float GetDeltaTime() { return ms_fDeltaTime; }

        // The real duration of the last frame, in seconds, paused or not
        static float GetRealDeltaTime() { return ms_fRealDeltaTime; }

        // The real time elapsed since the application started, in seconds
        static double GetTimeSinceStart();

        // The real time elapsed since the application started, in microseconds
        static unsigned long long GetTicks();

    private:
        static void NewFrame(const bool bPaused);

        static float ms_fDeltaTime;
        static float ms_fRealDeltaTime;

        friend class Framework;
    };
}

#endif // TIME_H_
