/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   ProfilerModule.h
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

#ifndef PROFILER_MODULE_H_
#define PROFILER_MODULE_H_

#include <cfloat>
#include <unordered_map>
#include <vector>

#include <SynesthesiaCore/modules/ImGuiModule.h>

namespace SynesthesiaCore
{
    class RenderPass;

    // Shows the CPU and GPU time of every render pass. GPU timings are only available when
    // the engine's profile markers are enabled, i.e. in Debug and Profile builds.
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
                const unsigned int _nameHash, float _timing, float _start, float _end,
                float _rootTiming, float _rootStart, float _rootEnd)
                : nameHash(_nameHash), timing(_timing), start(_start), end(_end)
                , rootTiming(_rootTiming), rootStart(_rootStart), rootEnd(_rootEnd)
            {
            }

            unsigned int nameHash;
            float timing, start, end;
            float rootTiming, rootStart, rootEnd;
        };

        struct GPUFrametimeHistoryEntry
        {
            GPUFrametimeHistoryEntry(float _timing, float _start)
                : timing(_timing)
                , start(_start)
            {}
            float timing, start;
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

#endif // PROFILER_MODULE_H_
