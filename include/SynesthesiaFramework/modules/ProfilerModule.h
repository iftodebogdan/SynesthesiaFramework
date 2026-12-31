#pragma once

#include <cfloat>
#include <unordered_map>
#include <vector>

#include <SynesthesiaFramework/modules/ImGuiModule.h>

namespace SynesthesiaFramework
{
    class RenderPass;

    // Shows the CPU and GPU time of every render pass. GPU timings are only available when
    // Synesthesia3D's profile markers are enabled, i.e. in Debug and Profile builds.
    class ProfilerModule : public Module
    {
    public:
        ProfilerModule(App& app, ImGuiModule& imgui);

        // The root of the render pass hierarchy to profile. All of its subpasses must have been added.
        void SetRootPass(const RenderPass& rootPass);

        const bool IsVisible() const { return m_bVisible; }
        void SetVisible(const bool bVisible) { m_bVisible = bVisible; }

        // Call this between ImGuiModule::BeginUI() and EndUI()
        void BuildUI();

    private:
        struct GPUProfileMarkerResultCacheEntry
        {
            GPUProfileMarkerResultCacheEntry(
                const unsigned int _nameHash, float _timing, double _start, double _end,
                float _rootTiming, double _rootStart, double _rootEnd)
                : nameHash(_nameHash), timing(_timing), start(_start), end(_end)
                , rootTiming(_rootTiming), rootStart(_rootStart), rootEnd(_rootEnd)
            {
            }

            unsigned int nameHash;
            float timing;
            double start, end;
            float rootTiming;
            double rootStart, rootEnd;
        };

        struct GPUFrametimeHistoryEntry
        {
            GPUFrametimeHistoryEntry(float _timing, double _start)
                : timing(_timing)
                , start(_start)
            {}
            float timing;
            double start;
        };

        class ProfileMarkerResultHistory
        {
        public:
            ProfileMarkerResultHistory()
                : m_nCurrBufferIdx(0u)
                , m_fTimeAccum(0.f)
            {}

            void Update(const float fDeltaTime);
            void AggregateResults(const unsigned int passNameHash, float& average, float& min, float& max) const;
            void AddMarkerResult(const unsigned int passNameHash, const float timing);

        private:
            struct GPUProfileMarkerResultAccumulator
            {
                float totalTime = 0.f;
                unsigned int count = 0u;

                float minTime = FLT_MAX;
                float maxTime = 0.f;
            };

            std::unordered_map<unsigned int, GPUProfileMarkerResultAccumulator> m_arrGPUProfileMarkerResultAccumulator[2];
            unsigned int m_nCurrBufferIdx;
            float m_fTimeAccum;
        };

        void DrawGPUFrametimeGraph();
        void DrawGPUProfileBars(const RenderPass* pass = nullptr, const unsigned int level = 0);
        void DrawCPUProfileDetails(const RenderPass* pass = nullptr, const unsigned int level = 0);
        void DrawGPUProfileDetails(const RenderPass* pass = nullptr, const unsigned int level = 0);
        void CleanGPUProfileMarkerResultCache(const unsigned int passNameHash);

        const RenderPass* m_pRootPass;
        bool m_bVisible;

        std::vector<GPUProfileMarkerResultCacheEntry> m_arrGPUProfileMarkerResultCache;
        std::vector<GPUFrametimeHistoryEntry> m_arrGPUFrametimeHistory;
        ProfileMarkerResultHistory m_tCPUProfileMarkerResultHistory;
        ProfileMarkerResultHistory m_tGPUProfileMarkerResultHistory;
    };
}
