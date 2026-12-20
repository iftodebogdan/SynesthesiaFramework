/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   RenderPass.cpp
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

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/Profiler.h>
#include <Synesthesia3D/utils/Hash.h>
using namespace Synesthesia3D;

#include <AppFramework/App.h>
#include <AppFramework/Framework.h>
#include <AppFramework/RenderPass.h>
using namespace AppFramework;

#if ENABLE_PROFILE_MARKERS
#define SCOPED_CPU_TIMER(ticks) RenderPass::ScopedCPUTimer scopedCPUTimer(ticks)
#else
#define SCOPED_CPU_TIMER(ticks)
#endif

RenderPass::RenderPass(const char* const passName, RenderPass* const parentPass)
    : m_szPassName(passName)
    , m_nPassNameHash(S3DHASH(passName))
    , m_nCPUTicks(0u)
{
    if (parentPass)
    {
        parentPass->AddSubpass(this);

        assert(m_nPassNameHash != parentPass->GetPassNameHash());
        m_nPassNameHash ^= parentPass->GetPassNameHash();
    }
}

RenderPass::~RenderPass()
{}

void RenderPass::AddSubpass(RenderPass* const subpass)
{
    m_arrSubpassList.push_back(subpass);
}

void RenderPass::Draw()
{
    SCOPED_CPU_TIMER(m_nCPUTicks);

    PUSH_PROFILE_MARKER_WITH_GPU_QUERY(GetPassName());
    DrawSubpasses();
    POP_PROFILE_MARKER();
}

void RenderPass::DrawSubpasses()
{
    for (unsigned int subpass = 0; subpass < m_arrSubpassList.size(); subpass++)
    {
        if (m_arrSubpassList[subpass] != nullptr)
        {
            SCOPED_CPU_TIMER(m_arrSubpassList[subpass]->m_nCPUTicks);

            PUSH_PROFILE_MARKER_WITH_GPU_QUERY(m_arrSubpassList[subpass]->GetPassName());
            m_arrSubpassList[subpass]->Update(AppMain->GetDeltaTime());
            m_arrSubpassList[subpass]->Draw();
            POP_PROFILE_MARKER();
        }
    }
}

void RenderPass::AllocateResources()
{
    AllocateSubpassResources();
}

void RenderPass::ReleaseResources()
{
    ReleaseSubpassResources();
}

void RenderPass::AllocateSubpassResources()
{
    for (unsigned int subpass = 0; subpass < m_arrSubpassList.size(); subpass++)
    {
        if (m_arrSubpassList[subpass] != nullptr)
        {
            m_arrSubpassList[subpass]->AllocateResources();
            m_arrSubpassList[subpass]->AllocateSubpassResources();
        }
    }
}

void RenderPass::ReleaseSubpassResources()
{
    for (unsigned int subpass = 0; subpass < m_arrSubpassList.size(); subpass++)
    {
        if (m_arrSubpassList[subpass] != nullptr)
        {
            m_arrSubpassList[subpass]->ReleaseResources();
            m_arrSubpassList[subpass]->ReleaseSubpassResources();
        }
    }
}

RenderPass::ScopedCPUTimer::ScopedCPUTimer(unsigned int& ticks)
    : m_nStartTicks(Framework::GetInstance()->GetTicks())
    , m_nTicks(ticks)
{

}

RenderPass::ScopedCPUTimer::~ScopedCPUTimer()
{
    m_nTicks = Framework::GetInstance()->GetTicks() - m_nStartTicks;
}
