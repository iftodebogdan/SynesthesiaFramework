#include "stdafx.h"

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/Profiler.h>
#include <Synesthesia3D/utils/Hash.h>
using namespace Synesthesia3D;

#include <SynesthesiaFramework/app/Time.h>
#include <SynesthesiaFramework/render/RenderPass.h>
using namespace SynesthesiaFramework;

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
            m_arrSubpassList[subpass]->Update(Time::GetDeltaTime());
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

RenderPass::ScopedCPUTimer::ScopedCPUTimer(unsigned long long& ticks)
    : m_nStartTicks(Time::GetTicks())
    , m_nTicks(ticks)
{

}

RenderPass::ScopedCPUTimer::~ScopedCPUTimer()
{
    m_nTicks = Time::GetTicks() - m_nStartTicks;
}
