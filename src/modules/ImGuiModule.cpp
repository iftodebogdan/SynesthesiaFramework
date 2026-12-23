/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   ImGuiModule.cpp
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

#include <gainput/gainput.h>

#include <imgui.h>
#include <imgui_internal.h>

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ResourceManager.h>
#include <Synesthesia3D/Texture.h>
#include <Synesthesia3D/RenderState.h>
#include <Synesthesia3D/VertexFormat.h>
#include <Synesthesia3D/IndexBuffer.h>
#include <Synesthesia3D/VertexBuffer.h>
using namespace Synesthesia3D;

#include <SynesthesiaCore/modules/ImGuiModule.h>
#include <SynesthesiaCore/app/App.h>
#include <SynesthesiaCore/render/RenderResource.h>
#include <SynesthesiaCore/render/ResourceDeclarations.h>
#include <SynesthesiaCore/app/Time.h>
using namespace gmtl;

namespace SynesthesiaCore
{
    namespace HLSL
    {
        #include "SynesthesiaCore/ImGui.hlsl"
    }

    static Shader UIShader("shaders/SynesthesiaCore/ImGui.hlsl");
}
using namespace SynesthesiaCore;

ImGuiModule::ImGuiModule(App& app)
    : Module(app)
    , m_pKeyboardDevice(nullptr)
    , m_pMouseDevice(nullptr)
    , m_nCurrBufferIdx(0u)
    , m_pFontTexture(nullptr)
    , m_nFontTextureIdx(~0u)
    , m_nDummyTex1DIdx(~0u)
    , m_nDummyTex3DIdx(~0u)
    , m_nDummyTexCubeIdx(~0u)
{
    for (unsigned int i = 0; i < BufferCount; i++)
    {
        m_nVfIdx[i] = ~0u;
        m_pVf[i] = nullptr;
        m_nIbIdx[i] = ~0u;
        m_pIb[i] = nullptr;
        m_nVbIdx[i] = ~0u;
        m_pVb[i] = nullptr;
    }
}

bool ImGuiModule::Init()
{
    gainput::InputManager& inputManager = *GetApp().GetInputManager();
    m_pMouseDevice = inputManager.CreateAndGetDevice<gainput::InputDeviceMouse>();
    m_pKeyboardDevice = inputManager.CreateAndGetDevice<gainput::InputDeviceKeyboard>();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.RenderDrawListsFn = nullptr;

    io.KeyMap[ImGuiKey_Tab]         = gainput::KeyTab;
    io.KeyMap[ImGuiKey_LeftArrow]   = gainput::KeyLeft;
    io.KeyMap[ImGuiKey_RightArrow]  = gainput::KeyRight;
    io.KeyMap[ImGuiKey_UpArrow]     = gainput::KeyUp;
    io.KeyMap[ImGuiKey_DownArrow]   = gainput::KeyDown;
    io.KeyMap[ImGuiKey_PageUp]      = gainput::KeyPageUp;
    io.KeyMap[ImGuiKey_PageDown]    = gainput::KeyPageDown;
    io.KeyMap[ImGuiKey_Home]        = gainput::KeyHome;
    io.KeyMap[ImGuiKey_End]         = gainput::KeyEnd;
    io.KeyMap[ImGuiKey_Delete]      = gainput::KeyDelete;
    io.KeyMap[ImGuiKey_Backspace]   = gainput::KeyBackSpace;
    io.KeyMap[ImGuiKey_Enter]       = gainput::KeyReturn;
    io.KeyMap[ImGuiKey_Escape]      = gainput::KeyEscape;
    io.KeyMap[ImGuiKey_A]           = gainput::KeyA;
    io.KeyMap[ImGuiKey_C]           = gainput::KeyC;
    io.KeyMap[ImGuiKey_V]           = gainput::KeyV;
    io.KeyMap[ImGuiKey_X]           = gainput::KeyX;
    io.KeyMap[ImGuiKey_Y]           = gainput::KeyY;
    io.KeyMap[ImGuiKey_Z]           = gainput::KeyZ;

    return true;
}

void ImGuiModule::OnResourcesLoaded()
{
    AllocateResources();
}

void ImGuiModule::Release()
{
    ReleaseResources();
    ImGui::Shutdown();
}

void ImGuiModule::BeginUI()
{
    const Vec2i displayResolution = Renderer::GetInstance()->GetDisplayResolution();

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)displayResolution[0], (float)displayResolution[1]);
    io.FontGlobalScale = Math::Max(io.DisplaySize.y / 1080.f, 1.f); // 1080p is the reference font size
    io.DeltaTime = Time::GetRealDeltaTime();

    UpdateImGuiInput();

    ImGui::NewFrame();
}

void ImGuiModule::EndUI()
{
    ImGui::Render();

    UpdateBuffers();

    HLSL::UI_Texture1D = m_nDummyTex1DIdx;
    HLSL::UI_Texture2D = m_nFontTextureIdx;
    HLSL::UI_Texture3D = m_nDummyTex3DIdx;
    HLSL::UI_TextureCube = m_nDummyTexCubeIdx;

    const ImGuiIO& io = ImGui::GetIO();
    const float L = 0.5f, R = io.DisplaySize.x + 0.5f, T = 0.5f, B = io.DisplaySize.y + 0.5f;
    HLSL::UIParams->UIProjMat.set(
        2.0f / (R - L), 0.0f, 0.0f, (L + R) / (L - R),
        0.0f, 2.0f / (T - B), 0.0f, (T + B) / (B - T),
        0.0f, 0.0f, 0.5f, 0.5f,
        0.0f, 0.0f, 0.0f, 1.0f
    );

    HLSL::UIParams->TextureSwitch = 2;
}

void ImGuiModule::Update(const float /*fDeltaTime*/)
{
    bool bUIHasFocus = GetApp().IsInputCaptured();

    if (const gainput::InputManager* const pInputManager = GetApp().GetInputManager())
    {
        const unsigned int maxButtonsDown = 32;
        gainput::DeviceButtonSpec buttonsDown[maxButtonsDown];
        const unsigned int reportedNumButtonsDown = (unsigned int)pInputManager->GetAnyButtonDown(buttonsDown, maxButtonsDown);

        // Ignore mouse axes, they're always active
        unsigned int numButtonsDown = reportedNumButtonsDown;
        for (unsigned int i = 0; i < reportedNumButtonsDown; i++)
        {
            if (pInputManager->GetDevice(buttonsDown[i].deviceId)->GetType() == gainput::InputDevice::DT_MOUSE)
            {
                if (buttonsDown[i].buttonId == gainput::MouseAxisX || buttonsDown[i].buttonId == gainput::MouseAxisY)
                {
                    numButtonsDown--;
                }
            }
        }

        if (numButtonsDown == 0)
        {
            if (bUIHasFocus)
            {
                if (!ImGui::IsAnyWindowHovered() && !ImGui::IsAnyItemActive())
                {
                    bUIHasFocus = false;
                }
            }
            else
            {
                if (ImGui::IsAnyWindowHovered() || ImGui::IsAnyItemActive())
                {
                    bUIHasFocus = true;
                }
            }
        }
    }

    if (const ImGuiWindow* const navWindow = ImGui::GetCurrentContext()->NavWindow)
    {
        if (const ImGuiWindow* const focusedRootWindow = navWindow->RootWindow)
        {
            if (focusedRootWindow->Flags & ImGuiWindowFlags_Modal)
            {
                bUIHasFocus = true;
            }
        }
    }

    GetApp().SetInputCaptured(bUIHasFocus);
}

void ImGuiModule::UpdateImGuiInput()
{
    ImGuiIO& io = ImGui::GetIO();

    // Pass current mouse position to ImGui
    io.MousePos.x = m_pMouseDevice->GetFloat(gainput::MouseAxisX) * io.DisplaySize.x;
    io.MousePos.y = m_pMouseDevice->GetFloat(gainput::MouseAxisY) * io.DisplaySize.y;

    // Pass input to ImGui
    if (GetApp().IsInputCaptured())
    {
        io.MouseDown[0] = m_pMouseDevice->GetBool(gainput::MouseButtonLeft);
        io.MouseDown[1] = m_pMouseDevice->GetBool(gainput::MouseButtonRight);
        io.MouseDown[2] = m_pMouseDevice->GetBool(gainput::MouseButtonMiddle);

        io.MouseWheel += m_pMouseDevice->GetBool(gainput::MouseButtonWheelUp) ? 1.f : 0.f;
        io.MouseWheel -= m_pMouseDevice->GetBool(gainput::MouseButtonWheelDown) ? 1.f : 0.f;

        io.AddInputCharacter(m_pKeyboardDevice->GetNextCharacter());

        io.KeysDown[gainput::KeyTab] = m_pKeyboardDevice->GetBool(gainput::KeyTab);
        io.KeysDown[gainput::KeyLeft] = m_pKeyboardDevice->GetBool(gainput::KeyLeft);
        io.KeysDown[gainput::KeyRight] = m_pKeyboardDevice->GetBool(gainput::KeyRight);
        io.KeysDown[gainput::KeyUp] = m_pKeyboardDevice->GetBool(gainput::KeyUp);
        io.KeysDown[gainput::KeyDown] = m_pKeyboardDevice->GetBool(gainput::KeyDown);
        io.KeysDown[gainput::KeyPageUp] = m_pKeyboardDevice->GetBool(gainput::KeyPageUp);
        io.KeysDown[gainput::KeyPageDown] = m_pKeyboardDevice->GetBool(gainput::KeyPageDown);
        io.KeysDown[gainput::KeyHome] = m_pKeyboardDevice->GetBool(gainput::KeyHome);
        io.KeysDown[gainput::KeyEnd] = m_pKeyboardDevice->GetBool(gainput::KeyEnd);
        io.KeysDown[gainput::KeyDelete] = m_pKeyboardDevice->GetBool(gainput::KeyDelete);
        io.KeysDown[gainput::KeyBackSpace] = m_pKeyboardDevice->GetBool(gainput::KeyBackSpace);
        io.KeysDown[gainput::KeyReturn] = m_pKeyboardDevice->GetBool(gainput::KeyReturn);
        io.KeysDown[gainput::KeyEscape] = m_pKeyboardDevice->GetBool(gainput::KeyEscape);
        io.KeysDown[gainput::KeyA] = m_pKeyboardDevice->GetBool(gainput::KeyA) && (m_pKeyboardDevice->GetBool(gainput::KeyCtrlL) || m_pKeyboardDevice->GetBool(gainput::KeyCtrlR));
        io.KeysDown[gainput::KeyC] = m_pKeyboardDevice->GetBool(gainput::KeyC) && (m_pKeyboardDevice->GetBool(gainput::KeyCtrlL) || m_pKeyboardDevice->GetBool(gainput::KeyCtrlR));
        io.KeysDown[gainput::KeyV] = m_pKeyboardDevice->GetBool(gainput::KeyV) && (m_pKeyboardDevice->GetBool(gainput::KeyCtrlL) || m_pKeyboardDevice->GetBool(gainput::KeyCtrlR));
        io.KeysDown[gainput::KeyX] = m_pKeyboardDevice->GetBool(gainput::KeyX) && (m_pKeyboardDevice->GetBool(gainput::KeyCtrlL) || m_pKeyboardDevice->GetBool(gainput::KeyCtrlR));
        io.KeysDown[gainput::KeyY] = m_pKeyboardDevice->GetBool(gainput::KeyY) && (m_pKeyboardDevice->GetBool(gainput::KeyCtrlL) || m_pKeyboardDevice->GetBool(gainput::KeyCtrlR));
        io.KeysDown[gainput::KeyZ] = m_pKeyboardDevice->GetBool(gainput::KeyZ) && (m_pKeyboardDevice->GetBool(gainput::KeyCtrlL) || m_pKeyboardDevice->GetBool(gainput::KeyCtrlR));

        io.KeyCtrl = m_pKeyboardDevice->GetBool(gainput::KeyCtrlL) || m_pKeyboardDevice->GetBool(gainput::KeyCtrlR);
        io.KeyShift = m_pKeyboardDevice->GetBool(gainput::KeyShiftL) || m_pKeyboardDevice->GetBool(gainput::KeyShiftR);
        io.KeyAlt = m_pKeyboardDevice->GetBool(gainput::KeyAltL) || m_pKeyboardDevice->GetBool(gainput::KeyAltR) || m_pKeyboardDevice->GetBool(gainput::KeyAltGr);
        io.KeySuper = m_pKeyboardDevice->GetBool(gainput::KeySuperL) || m_pKeyboardDevice->GetBool(gainput::KeySuperR);
    }
    else
    {
        // Reset input if UI is not in focus
        io.MouseDown[0] = false;
        io.MouseDown[1] = false;
        io.MouseDown[2] = false;

        io.KeysDown[gainput::KeyTab] = false;
        io.KeysDown[gainput::KeyLeft] = false;
        io.KeysDown[gainput::KeyRight] = false;
        io.KeysDown[gainput::KeyUp] = false;
        io.KeysDown[gainput::KeyDown] = false;
        io.KeysDown[gainput::KeyPageUp] = false;
        io.KeysDown[gainput::KeyPageDown] = false;
        io.KeysDown[gainput::KeyHome] = false;
        io.KeysDown[gainput::KeyEnd] = false;
        io.KeysDown[gainput::KeyDelete] = false;
        io.KeysDown[gainput::KeyBackSpace] = false;
        io.KeysDown[gainput::KeyReturn] = false;
        io.KeysDown[gainput::KeyEscape] = false;
        io.KeysDown[gainput::KeyA] = false;
        io.KeysDown[gainput::KeyC] = false;
        io.KeysDown[gainput::KeyV] = false;
        io.KeysDown[gainput::KeyX] = false;
        io.KeysDown[gainput::KeyY] = false;
        io.KeysDown[gainput::KeyZ] = false;

        io.KeyCtrl = false;
        io.KeyShift = false;
        io.KeyAlt = false;
        io.KeySuper = false;
    }
}

void ImGuiModule::AllocateResources()
{
    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    ResourceManager* ResMgr = RenderContext->GetResourceManager();
    if (!ResMgr)
        return;

    ImGuiIO& io = ImGui::GetIO();

    if (m_nFontTextureIdx == ~0u && !m_pFontTexture)
    {
        unsigned char* pixels;
        int width, height, bytes_per_pixel;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height, &bytes_per_pixel);

        m_nFontTextureIdx = ResMgr->CreateTexture(PF_A8R8G8B8, TT_2D, width, height);
        m_pFontTexture = ResMgr->GetTexture(m_nFontTextureIdx);

        m_pFontTexture->Lock(0, BL_WRITE_ONLY);
        assert(m_pFontTexture->GetMipSizeBytes() == width * height * bytes_per_pixel);
        memcpy(m_pFontTexture->GetMipData(), pixels, width * height * bytes_per_pixel);
        m_pFontTexture->Update();
        m_pFontTexture->Unlock();

        m_pFontTexture->SetFilter(SF_MIN_MAG_LINEAR_MIP_NONE);

        io.Fonts->TexID = m_pFontTexture;
    }

    for (unsigned int i = 0; i < BufferCount; i++)
    {
        m_nVfIdx[i] = ResMgr->CreateVertexFormat(
            3,
            VAS_POSITION, VAT_FLOAT2, 0,
            VAS_COLOR, VAT_UBYTE4, 0,
            VAS_TEXCOORD, VAT_FLOAT2, 0
        );
        m_pVf[i] = ResMgr->GetVertexFormat(m_nVfIdx[i]);
    }

    if (m_nDummyTex1DIdx == ~0u)
        m_nDummyTex1DIdx = ResMgr->CreateTexture(PF_A8, TT_1D, 1);

    if (m_nDummyTex3DIdx == ~0u)
        m_nDummyTex3DIdx = ResMgr->CreateTexture(PF_A8, TT_3D, 1, 1, 1);

    if (m_nDummyTexCubeIdx == ~0u)
        m_nDummyTexCubeIdx = ResMgr->CreateTexture(PF_A8, TT_CUBE, 1, 1);

    SetTextureView(0, 0, 0.f);
}

void ImGuiModule::ReleaseResources()
{
    Renderer* const RenderContext = Renderer::GetInstance();
    ResourceManager* const ResMgr = RenderContext ? RenderContext->GetResourceManager() : nullptr;
    ImGuiIO& io = ImGui::GetIO();

    if (!ResMgr)
        return;

    if (m_nFontTextureIdx != ~0u)
    {
        ResMgr->ReleaseTexture(m_nFontTextureIdx);
        m_nFontTextureIdx = ~0u;
        m_pFontTexture = nullptr;
        io.Fonts->TexID = nullptr;
    }

    for (unsigned int i = 0; i < BufferCount; i++)
    {
        if (m_nVfIdx[i] != ~0u)
        {
            ResMgr->ReleaseVertexFormat(m_nVfIdx[i]);
            m_nVfIdx[i] = ~0u;
            m_pVf[i] = nullptr;
        }

        if (m_nIbIdx[i] != ~0u)
        {
            ResMgr->ReleaseIndexBuffer(m_nIbIdx[i]);
            m_nIbIdx[i] = ~0u;
            m_pIb[i] = nullptr;
        }

        if (m_nVbIdx[i] != ~0u)
        {
            ResMgr->ReleaseVertexBuffer(m_nVbIdx[i]);
            m_nVbIdx[i] = ~0u;
            m_pVb[i] = nullptr;
        }
    }

    if (m_nDummyTex1DIdx != ~0u)
    {
        ResMgr->ReleaseTexture(m_nDummyTex1DIdx);
        m_nDummyTex1DIdx = ~0u;
    }

    if (m_nDummyTex3DIdx != ~0u)
    {
        ResMgr->ReleaseTexture(m_nDummyTex3DIdx);
        m_nDummyTex3DIdx = ~0u;
    }

    if (m_nDummyTexCubeIdx != ~0u)
    {
        ResMgr->ReleaseTexture(m_nDummyTexCubeIdx);
        m_nDummyTexCubeIdx = ~0u;
    }
}

void ImGuiModule::SetTextureView(const unsigned int mipLevel, const unsigned int cubeFace, const float depthSlice)
{
    HLSL::UIParams->MipLevel = (float)mipLevel;
    HLSL::UIParams->FaceIdx = (float)cubeFace;
    HLSL::UIParams->DepthSlice = depthSlice;
}

void ImGuiModule::UpdateBuffers()
{
    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    ResourceManager* ResMgr = RenderContext->GetResourceManager();
    if (!ResMgr)
        return;

    ImDrawData* drawData = ImGui::GetDrawData();
    if (!drawData)
        return;

    m_nCurrBufferIdx = (m_nCurrBufferIdx + 1) % BufferCount;

    const bool needsIbReallocation = !m_pIb[m_nCurrBufferIdx] || m_pIb[m_nCurrBufferIdx]->GetElementCount() < (unsigned int)drawData->TotalIdxCount;
    if (needsIbReallocation)
    {
        if (m_nIbIdx[m_nCurrBufferIdx] != ~0u)
        {
            ResMgr->ReleaseIndexBuffer(m_nIbIdx[m_nCurrBufferIdx]);
        }

        m_nIbIdx[m_nCurrBufferIdx] = ResMgr->CreateIndexBuffer(drawData->TotalIdxCount * 2u, sizeof(ImDrawIdx) == 2 ? IBF_INDEX16 : IBF_INDEX32, BU_DYNAMIC);
        m_pIb[m_nCurrBufferIdx] = ResMgr->GetIndexBuffer(m_nIbIdx[m_nCurrBufferIdx]);
        assert(sizeof(ImDrawIdx) == m_pIb[m_nCurrBufferIdx]->GetElementSize());

        //cout << "UI index buffer reallocation: " << drawData->TotalIdxCount << "/" << m_pIb[m_nCurrBufferIdx]->GetElementCount() << " indices req/alloc" << endl;
    }

    const bool needsVbReallocation = !m_pVb[m_nCurrBufferIdx] || m_pVb[m_nCurrBufferIdx]->GetElementCount() < (unsigned int)drawData->TotalVtxCount;
    if (needsVbReallocation)
    {
        if (m_nVbIdx[m_nCurrBufferIdx] != ~0u)
        {
            ResMgr->ReleaseVertexBuffer(m_nVbIdx[m_nCurrBufferIdx]);
        }

        m_nVbIdx[m_nCurrBufferIdx] = ResMgr->CreateVertexBuffer(m_pVf[m_nCurrBufferIdx], drawData->TotalVtxCount * 2u, m_pIb[m_nCurrBufferIdx], BU_DYNAMIC);
        m_pVb[m_nCurrBufferIdx] = ResMgr->GetVertexBuffer(m_nVbIdx[m_nCurrBufferIdx]);

        //cout << "UI vertex buffer reallocation: " << drawData->TotalVtxCount << "/" << m_pVb[m_nCurrBufferIdx]->GetElementCount() << " vertices req/alloc" << endl;
    }
    else if(needsIbReallocation)
    {
        // If only the index buffer was reallocated, we need to rebind the index buffer to the vertex buffer
        m_pVb[m_nCurrBufferIdx]->SetIndexBuffer(m_pIb[m_nCurrBufferIdx]);
    }

    m_pIb[m_nCurrBufferIdx]->Lock(BL_WRITE_ONLY);
    m_pVb[m_nCurrBufferIdx]->Lock(BL_WRITE_ONLY);

    for (int n = 0, vtxOffset = 0, idxOffset = 0; n < drawData->CmdListsCount; n++)
    {
        const ImDrawList* const cmdList = drawData->CmdLists[n];
        const ImDrawVert* vtxSrc = cmdList->VtxBuffer.Data;

        m_pIb[m_nCurrBufferIdx]->SetIndices(cmdList->IdxBuffer.Data, cmdList->IdxBuffer.Size, idxOffset);
        idxOffset += cmdList->IdxBuffer.Size;

        for (int i = 0; i < cmdList->VtxBuffer.Size; i++)
        {
            const s3dByte R = ((vtxSrc->col & 0x000000FF) >> 0);
            const s3dByte G = ((vtxSrc->col & 0x0000FF00) >> 8);
            const s3dByte B = ((vtxSrc->col & 0x00FF0000) >> 16);
            const s3dByte A = ((vtxSrc->col & 0xFF000000) >> 24);

            m_pVb[m_nCurrBufferIdx]->Position<Vec2f>(vtxOffset + i) = Vec2f(vtxSrc->pos.x, vtxSrc->pos.y);
            m_pVb[m_nCurrBufferIdx]->Color<s3dDword>(vtxOffset + i, 0) = (A << 24) | (R << 16) | (G << 8) | (B << 0); // RGBA --> ARGB for DirectX9
            m_pVb[m_nCurrBufferIdx]->TexCoord<Vec2f>(vtxOffset + i, 0) = Vec2f(vtxSrc->uv.x, vtxSrc->uv.y);

            vtxSrc++;
        }
        vtxOffset += cmdList->VtxBuffer.Size;
    }

    m_pIb[m_nCurrBufferIdx]->Update();
    m_pVb[m_nCurrBufferIdx]->Update();

    m_pIb[m_nCurrBufferIdx]->Unlock();
    m_pVb[m_nCurrBufferIdx]->Unlock();

    // Update draw data cache
    m_arrDrawData[m_nCurrBufferIdx].resize(drawData->CmdListsCount);
    for (unsigned int n = 0; n < m_arrDrawData[m_nCurrBufferIdx].size(); n++)
    {
        DrawCommandList& cmdList = m_arrDrawData[m_nCurrBufferIdx][n];
        cmdList.DrawCmd.resize(drawData->CmdLists[n]->CmdBuffer.Size);
        for (unsigned int i = 0; i < cmdList.DrawCmd.size(); i++)
        {
            DrawCommand& cmd = cmdList.DrawCmd[i];
            const ImVec4 clipRect = drawData->CmdLists[n]->CmdBuffer[i].ClipRect;
            cmd.ClipRect = Vec4f(clipRect.x, clipRect.y, clipRect.z, clipRect.w);
            cmd.ElemCount = drawData->CmdLists[n]->CmdBuffer[i].ElemCount;
            cmd.Texture = (Synesthesia3D::Texture*)(drawData->CmdLists[n]->CmdBuffer[i].TextureId);
        }
        cmdList.VtxBufferSize = drawData->CmdLists[n]->VtxBuffer.Size;
    }
}

void ImGuiModule::DrawUI()
{
    Renderer* RenderContext = Renderer::GetInstance();
    if (!RenderContext)
        return;

    RenderState* RSMgr = RenderContext->GetRenderStateManager();
    if (!RSMgr)
        return;

    if (!m_pVb[m_nCurrBufferIdx])
        return;

    // Setup render states
    const bool sRGBEnabled = RSMgr->GetSRGBWriteEnabled();
    const bool zWriteEnable = RSMgr->GetZWriteEnabled();
    const Cmp zFunc = RSMgr->GetZFunc();
    const ZBuffer zEnabled = RSMgr->GetZEnabled();
    const bool blendEnabled = RSMgr->GetColorBlendEnabled();
    const Blend dstBlend = RSMgr->GetColorDstBlend();
    const Blend srcBlend = RSMgr->GetColorSrcBlend();
    const bool scissorEnabled = RSMgr->GetScissorEnabled();
    const Cull cullMode = RSMgr->GetCullMode();

    RSMgr->SetSRGBWriteEnabled(false);
    RSMgr->SetZWriteEnabled(false);
    RSMgr->SetZFunc(CMP_ALWAYS);
    RSMgr->SetZEnabled(ZB_DISABLED);
    RSMgr->SetColorBlendEnabled(true);
    RSMgr->SetColorDstBlend(BLEND_INVSRCALPHA);
    RSMgr->SetColorSrcBlend(BLEND_SRCALPHA);
    RSMgr->SetScissorEnabled(true);
    RSMgr->SetCullMode(CULL_NONE);

    // Render geometry
    UIShader.Enable();
    for (unsigned int n = 0, vtxOffset = 0, idxOffset = 0; n < m_arrDrawData[m_nCurrBufferIdx].size(); n++)
    {
        const DrawCommandList& cmdList = m_arrDrawData[m_nCurrBufferIdx][n];
        for (unsigned int i = 0; i < cmdList.DrawCmd.size(); i++)
        {
            const DrawCommand& cmd = cmdList.DrawCmd[i];
            RSMgr->SetScissor(Vec2i(int(cmd.ClipRect[2] - cmd.ClipRect[0]), int(cmd.ClipRect[3] - cmd.ClipRect[1])), Vec2i(int(cmd.ClipRect[0]), int(cmd.ClipRect[1])));
            RSMgr->SetSRGBWriteEnabled(cmd.Texture->GetSRGBEnabled());

            const bool invalidateShaderConstants = cmd.Texture != m_pFontTexture || HLSL::UI_Texture2D != m_nFontTextureIdx || HLSL::UIParams->TextureSwitch[0] != 2;

            if (cmd.Texture != m_pFontTexture)
            {
                RSMgr->SetColorBlendEnabled(false);
            }
            else
            {
                RSMgr->SetColorBlendEnabled(true);
            }

            switch (cmd.Texture->GetTextureType())
            {
            case TT_1D:
                HLSL::UIParams->TextureSwitch = 1;
                HLSL::UI_Texture1D = cmd.Texture;
                break;
            case TT_2D:
                HLSL::UIParams->TextureSwitch = 2;
                HLSL::UI_Texture2D = cmd.Texture;
                break;
            case TT_3D:
                HLSL::UIParams->TextureSwitch = 3;
                HLSL::UI_Texture3D = cmd.Texture;
                break;
            case TT_CUBE:
                HLSL::UIParams->TextureSwitch = 4;
                HLSL::UI_TextureCube = cmd.Texture;
                break;
            }

            if (invalidateShaderConstants)
                UIShader.CommitShaderInputs();

            RenderContext->DrawVertexBuffer(m_pVb[m_nCurrBufferIdx], vtxOffset, cmd.ElemCount / 3, cmdList.VtxBufferSize, idxOffset);

            idxOffset += cmd.ElemCount;
        }
        vtxOffset += cmdList.VtxBufferSize;
    }
    UIShader.Disable();

    // Revert render states
    RSMgr->SetSRGBWriteEnabled(sRGBEnabled);
    RSMgr->SetZWriteEnabled(zWriteEnable);
    RSMgr->SetZFunc(zFunc);
    RSMgr->SetZEnabled(zEnabled);
    RSMgr->SetColorBlendEnabled(blendEnabled);
    RSMgr->SetColorDstBlend(dstBlend);
    RSMgr->SetColorSrcBlend(srcBlend);
    RSMgr->SetScissorEnabled(scissorEnabled);
    RSMgr->SetCullMode(cullMode);

    // Seems redundant, but fixes RTSS overlay
    RSMgr->SetScissor(RenderContext->GetDisplayResolution());
}
