/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   ProfilerModule.cpp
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

#include <cassert>
#include <unordered_set>

#include <imgui.h>

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/Profiler.h>
using namespace Synesthesia3D;

#include <SynesthesiaCore/modules/ProfilerModule.h>
#include <SynesthesiaCore/app/App.h>
#include <SynesthesiaCore/render/RenderPass.h>
#include <SynesthesiaCore/app/Time.h>
using namespace SynesthesiaCore;
using namespace gmtl;

#define FRAMETIME_GRAPH_HEIGHT (100.f)
#define FRAMETIME_GRAPH_HISTORY (10.f)

#define MARKER_RESULT_HISTORY (1.f)

ProfilerModule::ProfilerModule(App& app, ImGuiModule& imgui)
    : Module(app)
    , m_pRootPass(nullptr)
    , m_bVisible(ENABLE_PROFILE_MARKERS)
{
    DependsOn(imgui);
}

void ProfilerModule::SetRootPass(const RenderPass& rootPass)
{
    m_pRootPass = &rootPass;

#ifdef _DEBUG
    // Passes are told apart by the hash of their name, so make sure that there are no collisions
    std::unordered_set<unsigned int> passNameHashSet;
    auto traversePasses = [&passNameHashSet](auto&& traversePasses, const RenderPass& renderPass) -> void {
        const bool bIsUnique = passNameHashSet.insert(renderPass.GetPassNameHash()).second;
        assert(bIsUnique);
        for (const RenderPass* const subRenderPass : renderPass.GetSubpasses())
            traversePasses(traversePasses, *subRenderPass);
    };
    traversePasses(traversePasses, rootPass);
#endif
}

void ProfilerModule::BuildUI()
{
    m_tCPUProfileMarkerResultHistory.Update(Time::GetRealDeltaTime());
    m_tGPUProfileMarkerResultHistory.Update(Time::GetRealDeltaTime());
    if (GetApp().HasDisplayModeChanged())
        m_arrGPUFrametimeHistory.clear();

    if (!m_bVisible || !m_pRootPass)
        return;

    const ImGuiIO& io = ImGui::GetIO();
    const ImGuiStyle& style = ImGui::GetStyle();
    const float mainMenuBarHeight = ImGui::GetFontSize() + style.FramePadding.y;

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.75f));
    if (ImGui::Begin("GPU frametime graph", &m_bVisible, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs))
    {
        ImGui::SetWindowPos(ImVec2(style.WindowPadding.x, mainMenuBarHeight + style.WindowPadding.y));
        ImGui::SetWindowSize(ImVec2(io.DisplaySize.x - style.WindowPadding.x * 2.f, FRAMETIME_GRAPH_HEIGHT));
        DrawGPUFrametimeGraph();
        ImGui::End();
    }
    ImGui::PopStyleColor();

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    if (ImGui::Begin("GPU Profiler Bars", &m_bVisible, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs))
    {
        ImGui::SetWindowPos(ImVec2(style.WindowPadding.x, mainMenuBarHeight + FRAMETIME_GRAPH_HEIGHT + style.WindowPadding.y * 2.f));
        ImGui::SetWindowSize(ImVec2(io.DisplaySize.x - style.WindowPadding.x * 2.f, 0.f));
        DrawGPUProfileBars();
        ImGui::End();
    }
    ImGui::PopStyleColor();

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.75f));
    if (ImGui::Begin("CPU Profiler Details", &m_bVisible, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs))
    {
        ImGui::SetWindowPos(ImVec2(style.WindowPadding.x, io.DisplaySize.y - style.WindowPadding.y - ImGui::GetWindowHeight()));
        DrawCPUProfileDetails();
        ImGui::End();
    }
    if (ImGui::Begin("GPU Profiler Details", &m_bVisible, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs))
    {
        ImGui::SetWindowPos(ImVec2(io.DisplaySize.x - style.WindowPadding.x - ImGui::GetWindowWidth(), io.DisplaySize.y - style.WindowPadding.y - ImGui::GetWindowHeight()));
        DrawGPUProfileDetails();
        ImGui::End();
    }
    ImGui::PopStyleColor();
}

void ProfilerModule::CleanGPUProfileMarkerResultCache(const unsigned int passNameHash)
{
    // Clean up old cached profile marker results
    for (int i = (int)m_arrGPUProfileMarkerResultCache.size() - 1; i >= 0; i--)
    {
        if (passNameHash == m_arrGPUProfileMarkerResultCache[i].nameHash)
        {
            m_arrGPUProfileMarkerResultCache.erase(m_arrGPUProfileMarkerResultCache.begin() + i);
        }
    }
}

void ProfilerModule::DrawGPUFrametimeGraph()
{
    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    const ImGuiStyle& style = ImGui::GetStyle();

    float minTiming = FLT_MAX;
    float maxTiming = -FLT_MAX;

    // Update GPU frame time history buffer
    const GPUProfileMarkerResult* const rootMarker = RenderContext->GetProfiler()->RetrieveGPUProfileMarker(m_pRootPass->GetPassName());
    if (rootMarker)
    {
        const float rootTiming = rootMarker->GetTiming();
        const float rootStart = rootMarker->GetStart();
        m_arrGPUFrametimeHistory.push_back(GPUFrametimeHistoryEntry(rootTiming, rootStart));

        // Clean up entries older than FRAMETIME_GRAPH_HISTORY seconds
        for (int i = (int)m_arrGPUFrametimeHistory.size() - 1; i >= 0; i--)
        {
            if (m_arrGPUFrametimeHistory[i].start < rootStart - FRAMETIME_GRAPH_HISTORY * 1000000.f || m_arrGPUFrametimeHistory[i].start > rootStart)
            {
                m_arrGPUFrametimeHistory.erase(m_arrGPUFrametimeHistory.begin() + i);
            }
            else
            {
                if (m_arrGPUFrametimeHistory[i].timing < minTiming)
                {
                    minTiming = m_arrGPUFrametimeHistory[i].timing;
                }

                if (m_arrGPUFrametimeHistory[i].timing > maxTiming)
                {
                    maxTiming = m_arrGPUFrametimeHistory[i].timing;
                }
            }
        }
    }

    if (m_arrGPUFrametimeHistory.size() > 0)
    {
        const float widthFactor = Math::clamp((m_arrGPUFrametimeHistory.back().start - m_arrGPUFrametimeHistory.front().start) / (FRAMETIME_GRAPH_HISTORY * 1000000.f), 0.f, 1.f);
        const float width = ImGui::GetWindowWidth() - style.WindowPadding.x * 2.f;
        const float height = FRAMETIME_GRAPH_HEIGHT - ImGui::GetFontSize() * 2.f - style.WindowPadding.y * 2.f - style.FramePadding.y * 2.f;

        const ImVec2 graphSize(widthFactor * width, height);

        const float lineR = maxTiming > 1000.f / 60.f;
        const float lineG = maxTiming < 1000.f / 30.f;

        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_PlotLines, ImVec4(lineR, lineG, 0.0f, 1.f));

        ImGui::Text("%7.3f ms (%6.3f fps)", maxTiming, 1000.f / maxTiming);
        ImGui::SetCursorPosX((1.f - widthFactor) * width + style.WindowPadding.x);
        ImGui::PlotLines("", &(m_arrGPUFrametimeHistory[0].timing), (int)m_arrGPUFrametimeHistory.size(), 0, nullptr, minTiming, maxTiming, graphSize, sizeof(GPUFrametimeHistoryEntry));
        ImGui::Text("%7.3f ms (%6.3f fps)", minTiming, 1000.f / minTiming);

        ImGui::PopStyleColor();
        ImGui::PopStyleColor();
    }
}

void ProfilerModule::DrawGPUProfileBars(const RenderPass* pass, const unsigned int level)
{
    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    const ImGuiStyle& style = ImGui::GetStyle();

    if (pass == nullptr)
        pass = m_pRootPass;

    if (pass)
    {
        const GPUProfileMarkerResult* const marker = RenderContext->GetProfiler()->RetrieveGPUProfileMarker(pass->GetPassName());
        float timing = marker ? marker->GetTiming() : 0.f;
        float start = marker ? marker->GetStart() : 0.f;
        float end = marker ? marker->GetEnd() : 0.f;

        const GPUProfileMarkerResult* const rootMarker = RenderContext->GetProfiler()->RetrieveGPUProfileMarker(m_pRootPass->GetPassName());
        float rootTiming = rootMarker ? rootMarker->GetTiming() : 0.f;
        float rootStart = rootMarker ? rootMarker->GetStart() : 0.f;
        float rootEnd = rootMarker ? rootMarker->GetEnd() : 0.f;

        if (level > 0 && timing > 0.f)
        {
            // Add this profile marker result to the cache
            if (start >= rootStart && end <= rootEnd)
            {
                CleanGPUProfileMarkerResultCache(pass->GetPassNameHash());

                // Profile marker result is from current frame
                m_arrGPUProfileMarkerResultCache.push_back(GPUProfileMarkerResultCacheEntry(pass->GetPassNameHash(), timing, start, end, rootTiming, rootStart, rootEnd));
            }
            else
            {
                // Profile marker result is from a future frame
                m_arrGPUProfileMarkerResultCache.push_back(GPUProfileMarkerResultCacheEntry(pass->GetPassNameHash(), timing, start, end, 0.f, 0.f, 0.f));
            }

            // Add root timings to incomplete cached profile marker results (if applicable)
            for (unsigned int i = 0; i < m_arrGPUProfileMarkerResultCache.size(); i++)
            {
                if (m_arrGPUProfileMarkerResultCache[i].rootTiming == 0.f)
                {
                    if (m_arrGPUProfileMarkerResultCache[i].start >= rootStart && m_arrGPUProfileMarkerResultCache[i].end <= rootEnd)
                    {
                        GPUProfileMarkerResultCacheEntry entry = m_arrGPUProfileMarkerResultCache[i];
                        entry.rootTiming = rootTiming;
                        entry.rootStart = rootStart;
                        entry.rootEnd = rootEnd;

                        CleanGPUProfileMarkerResultCache(entry.nameHash);

                        m_arrGPUProfileMarkerResultCache.push_back(entry);
                    }
                }
            }

            // This profile marker result is from a future frame so try and find an older profile marker result from the cache
            if (start > rootEnd)
            {
                for (int i = (int)m_arrGPUProfileMarkerResultCache.size() - 1; i >= 0; i--)
                {
                    if (pass->GetPassNameHash() == m_arrGPUProfileMarkerResultCache[i].nameHash && m_arrGPUProfileMarkerResultCache[i].rootTiming != 0.f)
                    {
                        timing = m_arrGPUProfileMarkerResultCache[i].timing;
                        start = m_arrGPUProfileMarkerResultCache[i].start;
                        end = m_arrGPUProfileMarkerResultCache[i].end;
                        rootTiming = m_arrGPUProfileMarkerResultCache[i].rootTiming;
                        rootStart = m_arrGPUProfileMarkerResultCache[i].rootStart;
                        rootEnd = m_arrGPUProfileMarkerResultCache[i].rootEnd;
                        break;
                    }
                }
            }

            float barLeft, barRight;
            Math::lerp(
                barLeft,
                (start - rootStart) / (rootEnd - rootStart),
                style.WindowPadding.x, ImGui::GetWindowWidth() - style.WindowPadding.x
            );
            Math::lerp(barRight,
                (end - rootStart) / (rootEnd - rootStart),
                style.WindowPadding.x, ImGui::GetWindowWidth() - style.WindowPadding.x
            );

            barLeft += 0.5f;
            barRight -= 0.5f;

            const float barHeight = ImGui::GetFontSize() + style.FramePadding.y * 2.f;
            ImVec2 barSize = ImVec2(barRight - barLeft, barHeight);

            ImGui::SetCursorPosX(barLeft);
            ImGui::SetCursorPosY((level - 1) * (barHeight + style.FramePadding.y) + style.WindowPadding.y);

            const unsigned int passNameHash = pass->GetPassNameHash();
            const float R = ((passNameHash & 0x000000FF) >> 0) / 255.f;
            const float G = ((passNameHash & 0x0000FF00) >> 8) / 255.f;
            const float B = ((passNameHash & 0x00FF0000) >> 16) / 255.f;
            const float luma = R * 0.299f + G * 0.587f + B * 0.114f;

            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(R, G, B, 0.75f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(luma < 0.5f, luma < 0.5f, luma < 0.5f, 1.f));
            ImGui::PlotLines("", &timing, 0, 0, pass->GetPassName(), 0.f, 0.f, barSize);
            ImGui::PopStyleColor();
            ImGui::PopStyleColor();
        }

        for (unsigned int i = 0; i < (unsigned int)pass->GetSubpasses().size(); i++)
        {
            DrawGPUProfileBars(pass->GetSubpasses()[i], level + 1);
        }
    }
}

void ProfilerModule::DrawCPUProfileDetails(const RenderPass* pass, const unsigned int level)
{
    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    const ImGuiStyle& style = ImGui::GetStyle();

    const char* cpuSuffix = "";
    if (pass == nullptr)
    {
        pass = m_pRootPass;
        cpuSuffix = " (CPU)";
    }

    if (pass)
    {
        const float timing = pass->GetLastCPUTimeMs();

        m_tCPUProfileMarkerResultHistory.AddMarkerResult(pass->GetPassNameHash(), timing);

        float average, min, max;
        m_tCPUProfileMarkerResultHistory.AggregateResults(pass->GetPassNameHash(), average, min, max);

        ImGui::Text("%s%s: %5.3f ms (min/avg/max %5.3f/%5.3f/%5.3f ms)", pass->GetPassName(), cpuSuffix, timing, min, average, max);

        for (unsigned int i = 0; i < (unsigned int)pass->GetSubpasses().size(); i++)
        {
            ImGui::Indent();
            DrawCPUProfileDetails(pass->GetSubpasses()[i], level + 1);
            ImGui::Unindent();
        }
    }
}

void ProfilerModule::DrawGPUProfileDetails(const RenderPass* pass, const unsigned int level)
{
    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    const ImGuiStyle& style = ImGui::GetStyle();

    const char* gpuSuffix = "";
    if (pass == nullptr)
    {
        pass = m_pRootPass;
        gpuSuffix = " (GPU)";
    }

    if (pass)
    {
        const GPUProfileMarkerResult* const marker = RenderContext->GetProfiler()->RetrieveGPUProfileMarker(pass->GetPassName());
        const float timing = marker ? marker->GetTiming() : 0.f;

        m_tGPUProfileMarkerResultHistory.AddMarkerResult(pass->GetPassNameHash(), timing);

        float average, min, max;
        m_tGPUProfileMarkerResultHistory.AggregateResults(pass->GetPassNameHash(), average, min, max);

        ImGui::Text("%s%s: %5.3f ms (min/avg/max %5.3f/%5.3f/%5.3f ms)", pass->GetPassName(), gpuSuffix, timing, min, average, max);

        for (unsigned int i = 0; i < (unsigned int)pass->GetSubpasses().size(); i++)
        {
            ImGui::Indent();
            DrawGPUProfileDetails(pass->GetSubpasses()[i], level + 1);
            ImGui::Unindent();
        }
    }
}

void ProfilerModule::ProfileMarkerResultHistory::Update(const float fDeltaTime)
{
    m_fTimeAccum += fDeltaTime;

    if (m_fTimeAccum >= MARKER_RESULT_HISTORY)
    {
        m_fTimeAccum = 0.f;
        m_nCurrBufferIdx = (m_nCurrBufferIdx + 1) % 2;
        m_arrGPUProfileMarkerResultAccumulator[m_nCurrBufferIdx].clear();
    }
}

void ProfilerModule::ProfileMarkerResultHistory::AggregateResults(const unsigned int passNameHash, float& average, float& min, float& max) const
{
    const int historyBufferIdx = (m_nCurrBufferIdx + 1) % 2;
    const auto& accumulator = m_arrGPUProfileMarkerResultAccumulator[historyBufferIdx].find(passNameHash);

    if (accumulator != m_arrGPUProfileMarkerResultAccumulator[historyBufferIdx].end())
    {
        average = accumulator->second.totalTime / accumulator->second.count;
        min = accumulator->second.minTime;
        max = accumulator->second.maxTime;
    }
    else
    {
        average = 0.f;
        min = 0.f;
        max = 0.f;
    }
}

void ProfilerModule::ProfileMarkerResultHistory::AddMarkerResult(const unsigned int passNameHash, const float timing)
{
    GPUProfileMarkerResultAccumulator& accumulator = m_arrGPUProfileMarkerResultAccumulator[m_nCurrBufferIdx][passNameHash];
    accumulator.totalTime += timing;
    accumulator.count++;
    accumulator.minTime = Math::Min(accumulator.minTime, timing);
    accumulator.maxTime = Math::Max(accumulator.maxTime, timing);
}
