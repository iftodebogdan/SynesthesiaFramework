#include "stdafx.h"
#include "TestApp.h"

#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/app/Time.h>
#include <SynesthesiaFramework/modules/Module.h>
using namespace SynesthesiaFramework;

namespace
{
    typedef std::vector<std::string> Calls;

    class TestModule : public Module
    {
    public:
        TestModule(App& app, const std::string& name, Calls& calls, const Module* const pDependency = nullptr)
            : Module(app)
            , m_szName(name)
            , m_arrCalls(calls)
        {
            if (pDependency)
                DependsOn(*pDependency);
        }

        bool m_bSucceeds = true;

    private:
        bool Init() override { m_arrCalls.push_back(m_szName + " Init"); return m_bSucceeds; }
        void OnResourcesLoaded() override { m_arrCalls.push_back(m_szName + " OnResourcesLoaded"); }
        void Update(const float) override { m_arrCalls.push_back(m_szName + " Update"); }
        void Release() override { m_arrCalls.push_back(m_szName + " Release"); }

        const std::string m_szName;
        Calls& m_arrCalls;
    };

    class AppWithModules : public App
    {
    public:
        AppWithModules(Calls& calls, const bool bModuleSucceeds = true)
            : m_arrCalls(calls)
            , m_tFirst(*this, "first", calls)
            , m_tSecond(*this, "second", calls, &m_tFirst)
        {
            m_tSecond.m_bSucceeds = bModuleSucceeds;
        }

    private:
        bool OnInit() override { m_arrCalls.push_back("app OnInit"); return true; }
        void OnLoadResources() override { m_arrCalls.push_back("app OnLoadResources"); }
        void OnUpdate(const float) override { m_arrCalls.push_back("app OnUpdate"); }
        void OnDraw() override { m_arrCalls.push_back("app OnDraw"); AppWindow::GetInstance()->Quit(); }
        void OnRelease() override { m_arrCalls.push_back("app OnRelease"); }

        Calls& m_arrCalls;
        TestModule m_tFirst;
        TestModule m_tSecond;
    };

    struct Frame
    {
        float fDeltaTime;
        float fRealDeltaTime;
        unsigned long long nUpdateTicks; // when the update started
        unsigned long long nDrawTicks;   // when drawing ended
    };

    class AppWithFrames : public App
    {
    public:
        AppWithFrames(std::vector<Frame>& frames, const size_t pausedFrame) : m_arrFrames(frames), m_nPausedFrame(pausedFrame) {}

    private:
        void OnUpdate(const float fDeltaTime) override
        {
            m_arrFrames.push_back({ fDeltaTime, Time::GetRealDeltaTime(), Time::GetTicks(), 0 });
            EXPECT_EQ(Time::GetDeltaTime(), fDeltaTime);
        }

        void OnDraw() override
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            AppWindow::GetInstance()->PauseUpdate(m_arrFrames.size() == m_nPausedFrame);
            if (m_arrFrames.size() == 10)
                AppWindow::GetInstance()->Quit();
            m_arrFrames.back().nDrawTicks = Time::GetTicks();
        }

        std::vector<Frame>& m_arrFrames;
        const size_t m_nPausedFrame;
    };
}

TEST(AppTest, CallsModulesInOrder)
{
    Calls calls;
    EXPECT_EQ(EXIT_SUCCESS, RunApp([&] { return new AppWithModules(calls); }));

    const Calls expected =
    {
        "first Init", "second Init", "app OnInit",
        "first OnResourcesLoaded", "second OnResourcesLoaded", "app OnLoadResources",
        "first Update", "second Update", "app OnUpdate", "app OnDraw",
        "app OnRelease", "second Release", "first Release"
    };
    EXPECT_EQ(expected, calls);
}

TEST(AppTest, ChecksTheOrderOfModules)
{
    class App : public SynesthesiaFramework::App
    {
        void OnUpdate(const float) override {}
        void OnDraw() override {}
    };

    Calls calls;
    App app, other;
    const TestModule elsewhere(other, "elsewhere", calls);
    EXPECT_DEBUG_DEATH(TestModule(app, "module", calls, &elsewhere), "m_arrModules");
}

TEST(AppTest, EndsIfAModuleFails)
{
    Calls calls;
    EXPECT_EXIT(RunApp([&] { return new AppWithModules(calls, false); }), testing::ExitedWithCode(EXIT_FAILURE), "could not be initialized");
}

TEST(AppTest, NamesTheAPIsIfTheOptionIsWrong)
{
    Calls calls;
    EXPECT_EXIT(RunApp([&] { return new AppWithModules(calls); }, { "-api", "opengl" }), testing::ExitedWithCode(EXIT_FAILURE), "d3d12");
}

TEST(TimeTest, MeasuresFrames)
{
    std::vector<Frame> frames;
    EXPECT_EQ(EXIT_SUCCESS, RunApp([&] { return new AppWithFrames(frames, 5); }));
    ASSERT_EQ(10u, frames.size());
    for (size_t i = 2; i < frames.size(); i++)
    {
        SCOPED_TRACE("frame " + std::to_string(i));
        // The clock advances between the end of a frame and the next update
        const float shortest = (frames[i - 1].nDrawTicks - frames[i - 1].nUpdateTicks) / 1e6f;
        const float longest = (frames[i].nUpdateTicks - frames[i - 2].nDrawTicks) / 1e6f;
        EXPECT_GE(frames[i].fRealDeltaTime, shortest - 1e-5f);
        EXPECT_LE(frames[i].fRealDeltaTime, longest + 1e-5f);
        EXPECT_EQ(i == 5 ? 0.f : frames[i].fRealDeltaTime, frames[i].fDeltaTime);
    }
}

TEST(TimeTest, IsFixedIfDeterministic)
{
    std::vector<Frame> frames;
    EXPECT_EQ(EXIT_SUCCESS, RunApp([&] { return new AppWithFrames(frames, 5); }, { "-deterministic" }));
    ASSERT_EQ(10u, frames.size());
    for (size_t i = 0; i < frames.size(); i++)
    {
        EXPECT_EQ(1.f / 60.f, frames[i].fRealDeltaTime);
        EXPECT_EQ(i == 5 ? 0.f : 1.f / 60.f, frames[i].fDeltaTime);
    }
}
