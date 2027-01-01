#pragma once

namespace SynesthesiaFramework
{
    // The application's clock. The framework advances it once per frame, before updating the app.
    class Time
    {
    public:
        // The time step of the application, in seconds: zero while updates are paused
        static float GetDeltaTime() { return ms_fDeltaTime; }

        // The real duration of the last frame, in seconds, paused or not. Always 1/60 with the option "-deterministic"
        static float GetRealDeltaTime() { return ms_fRealDeltaTime; }

        // The real time elapsed since the application started, in seconds
        static double GetTimeSinceStart();

        // The real time elapsed since the application started, in microseconds
        static unsigned long long GetTicks();

    private:
        static void NewFrame(const bool bPaused);

        static float ms_fDeltaTime;
        static float ms_fRealDeltaTime;

        friend class AppWindow;
    };
}
