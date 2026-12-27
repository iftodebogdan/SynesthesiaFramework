#include "stdafx.h"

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

#include <SynesthesiaFramework/modules/ImGuiModule.h>
#include <SynesthesiaFramework/app/App.h>
#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/app/Input.h>
#include <SynesthesiaFramework/render/RenderResource.h>
#include <SynesthesiaFramework/render/ResourceDeclarations.h>
#include <SynesthesiaFramework/app/Time.h>
using namespace gmtl;

namespace SynesthesiaFramework
{
    namespace HLSL
    {
        #include "SynesthesiaFramework/ImGui.hlsl"
    }

    static Shader UIShader("shaders/SynesthesiaFramework/ImGui.hlsl");
}
using namespace SynesthesiaFramework;

ImGuiModule::ImGuiModule(App& app)
    : Module(app)
    , m_bHasFocus(false)
    , m_bOpaqueImages(false)
    , m_nCurrBufferIdx(0u)
    , m_pFontTexture(nullptr)
{
    for (unsigned int i = 0; i < BufferCount; i++)
    {
        m_pVf[i] = nullptr;
        m_pIb[i] = nullptr;
        m_pVb[i] = nullptr;
    }
}

bool ImGuiModule::Init()
{
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.RenderDrawListsFn = nullptr;

    io.KeyMap[ImGuiKey_Tab]         = (int)Key::Tab;
    io.KeyMap[ImGuiKey_LeftArrow]   = (int)Key::Left;
    io.KeyMap[ImGuiKey_RightArrow]  = (int)Key::Right;
    io.KeyMap[ImGuiKey_UpArrow]     = (int)Key::Up;
    io.KeyMap[ImGuiKey_DownArrow]   = (int)Key::Down;
    io.KeyMap[ImGuiKey_PageUp]      = (int)Key::PageUp;
    io.KeyMap[ImGuiKey_PageDown]    = (int)Key::PageDown;
    io.KeyMap[ImGuiKey_Home]        = (int)Key::Home;
    io.KeyMap[ImGuiKey_End]         = (int)Key::End;
    io.KeyMap[ImGuiKey_Delete]      = (int)Key::Delete;
    io.KeyMap[ImGuiKey_Backspace]   = (int)Key::Backspace;
    io.KeyMap[ImGuiKey_Enter]       = (int)Key::Enter;
    io.KeyMap[ImGuiKey_Escape]      = (int)Key::Escape;
    io.KeyMap[ImGuiKey_A]           = (int)Key::A;
    io.KeyMap[ImGuiKey_C]           = (int)Key::C;
    io.KeyMap[ImGuiKey_V]           = (int)Key::V;
    io.KeyMap[ImGuiKey_X]           = (int)Key::X;
    io.KeyMap[ImGuiKey_Y]           = (int)Key::Y;
    io.KeyMap[ImGuiKey_Z]           = (int)Key::Z;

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

    AppWindow::GetInstance()->EnableTextInput(io.WantTextInput);
}

void ImGuiModule::EndUI()
{
    ImGui::Render();

    UpdateBuffers();

    HLSL::UI_Texture1D = m_hDummyTex1D;
    HLSL::UI_Texture2D = m_hFontTexture;
    HLSL::UI_Texture3D = m_hDummyTex3D;
    HLSL::UI_TextureCube = m_hDummyTexCube;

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
    // The focus does not change hands in the middle of a click or a key press
    if (!Input::IsAnythingDown())
        m_bHasFocus = ImGui::IsAnyWindowHovered() || ImGui::IsAnyItemActive();

    if (const ImGuiWindow* const navWindow = ImGui::GetCurrentContext()->NavWindow)
    {
        if (const ImGuiWindow* const focusedRootWindow = navWindow->RootWindow)
        {
            if (focusedRootWindow->Flags & ImGuiWindowFlags_Modal)
            {
                m_bHasFocus = true;
            }
        }
    }
}

void ImGuiModule::UpdateImGuiInput()
{
    ImGuiIO& io = ImGui::GetIO();

    // The backbuffer can have another size than the window
    const Vec2i viewportSize = GetApp().GetViewportSize();
    Input::GetMousePosition(io.MousePos.x, io.MousePos.y);
    io.MousePos.x *= io.DisplaySize.x / viewportSize[0];
    io.MousePos.y *= io.DisplaySize.y / viewportSize[1];

    // Without the focus, nothing is pressed as far as the UI is concerned
    io.MouseDown[0] = m_bHasFocus && Input::IsDown(MouseButton::Left);
    io.MouseDown[1] = m_bHasFocus && Input::IsDown(MouseButton::Right);
    io.MouseDown[2] = m_bHasFocus && Input::IsDown(MouseButton::Middle);

    for (int key = 0; key < (int)Key::Count; key++)
        io.KeysDown[key] = m_bHasFocus && Input::IsDown((Key)key);

    io.KeyCtrl = io.KeysDown[(int)Key::LeftCtrl] || io.KeysDown[(int)Key::RightCtrl];
    io.KeyShift = io.KeysDown[(int)Key::LeftShift] || io.KeysDown[(int)Key::RightShift];
    io.KeyAlt = io.KeysDown[(int)Key::LeftAlt] || io.KeysDown[(int)Key::RightAlt];
    io.KeySuper = io.KeysDown[(int)Key::LeftSuper] || io.KeysDown[(int)Key::RightSuper];

    if (m_bHasFocus)
    {
        io.MouseWheel += Input::GetMouseWheel();
        io.AddInputCharactersUTF8(Input::GetText().c_str());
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

    if (!m_hFontTexture)
    {
        unsigned char* pixels;
        int width, height, bytes_per_pixel;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height, &bytes_per_pixel);

        m_hFontTexture = ResMgr->CreateTexture(PF_A8R8G8B8, TT_2D, width, height);
        m_pFontTexture = ResMgr->GetTexture(m_hFontTexture);

        m_pFontTexture->Lock(0, BL_WRITE_ONLY);
        assert(m_pFontTexture->GetMipSizeBytes() == width * height * bytes_per_pixel);
        memcpy(m_pFontTexture->GetMipData(), pixels, width * height * bytes_per_pixel);
        m_pFontTexture->Update();
        m_pFontTexture->Unlock();

        m_pFontTexture->SetFilter(SF_MIN_MAG_LINEAR_MIP_NONE);

        io.Fonts->TexID = GetTextureID(m_hFontTexture);
    }

    for (unsigned int i = 0; i < BufferCount; i++)
    {
        m_hVf[i] = ResMgr->CreateVertexFormat(
            3,
            VAS_POSITION, VAT_FLOAT2, 0,
            VAS_COLOR, VAT_UBYTE4, 0,
            VAS_TEXCOORD, VAT_FLOAT2, 0
        );
        m_pVf[i] = ResMgr->GetVertexFormat(m_hVf[i]);
    }

    if (!m_hDummyTex1D)
        m_hDummyTex1D = ResMgr->CreateTexture(PF_A8, TT_1D, 1);

    if (!m_hDummyTex3D)
        m_hDummyTex3D = ResMgr->CreateTexture(PF_A8, TT_3D, 1, 1, 1);

    if (!m_hDummyTexCube)
        m_hDummyTexCube = ResMgr->CreateTexture(PF_A8, TT_CUBE, 1, 1);

    SetTextureView(0, 0, 0.f, false);
}

void ImGuiModule::ReleaseResources()
{
    Renderer* const RenderContext = Renderer::GetInstance();
    ResourceManager* const ResMgr = RenderContext ? RenderContext->GetResourceManager() : nullptr;
    ImGuiIO& io = ImGui::GetIO();

    if (!ResMgr)
        return;

    ResMgr->ReleaseTexture(m_hFontTexture);
    m_pFontTexture = nullptr;
    io.Fonts->TexID = nullptr;

    for (unsigned int i = 0; i < BufferCount; i++)
    {
        ResMgr->ReleaseVertexBuffer(m_hVb[i]);
        m_pVb[i] = nullptr;

        ResMgr->ReleaseIndexBuffer(m_hIb[i]);
        m_pIb[i] = nullptr;

        ResMgr->ReleaseVertexFormat(m_hVf[i]);
        m_pVf[i] = nullptr;
    }

    ResMgr->ReleaseTexture(m_hDummyTex1D);
    ResMgr->ReleaseTexture(m_hDummyTex3D);
    ResMgr->ReleaseTexture(m_hDummyTexCube);
}

void ImGuiModule::SetTextureView(const unsigned int mipLevel, const unsigned int cubeFace, const float depthSlice, const bool bOpaque)
{
    m_bOpaqueImages = bOpaque;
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
        if (m_hIb[m_nCurrBufferIdx])
        {
            ResMgr->ReleaseIndexBuffer(m_hIb[m_nCurrBufferIdx]);
        }

        m_hIb[m_nCurrBufferIdx] = ResMgr->CreateIndexBuffer(drawData->TotalIdxCount * 2u, sizeof(ImDrawIdx) == 2 ? IBF_INDEX16 : IBF_INDEX32, BU_DYNAMIC);
        m_pIb[m_nCurrBufferIdx] = ResMgr->GetIndexBuffer(m_hIb[m_nCurrBufferIdx]);
        assert(sizeof(ImDrawIdx) == m_pIb[m_nCurrBufferIdx]->GetElementSize());

        //cout << "UI index buffer reallocation: " << drawData->TotalIdxCount << "/" << m_pIb[m_nCurrBufferIdx]->GetElementCount() << " indices req/alloc" << endl;
    }

    const bool needsVbReallocation = !m_pVb[m_nCurrBufferIdx] || m_pVb[m_nCurrBufferIdx]->GetElementCount() < (unsigned int)drawData->TotalVtxCount;
    if (needsVbReallocation)
    {
        if (m_hVb[m_nCurrBufferIdx])
        {
            ResMgr->ReleaseVertexBuffer(m_hVb[m_nCurrBufferIdx]);
        }

        m_hVb[m_nCurrBufferIdx] = ResMgr->CreateVertexBuffer(m_pVf[m_nCurrBufferIdx], drawData->TotalVtxCount * 2u, m_pIb[m_nCurrBufferIdx], BU_DYNAMIC);
        m_pVb[m_nCurrBufferIdx] = ResMgr->GetVertexBuffer(m_hVb[m_nCurrBufferIdx]);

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
            cmd.Texture.nValue = (unsigned int)(uintptr_t)drawData->CmdLists[n]->CmdBuffer[i].TextureId;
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
    ResourceManager* ResMgr = RenderContext->GetResourceManager();
    if (!RSMgr || !ResMgr)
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
            const Synesthesia3D::Texture* const texture = ResMgr->GetTexture(cmd.Texture);
            if (!texture)
            {
                idxOffset += cmd.ElemCount;
                continue;
            }

            RSMgr->SetScissor(Vec2i(int(cmd.ClipRect[2] - cmd.ClipRect[0]), int(cmd.ClipRect[3] - cmd.ClipRect[1])), Vec2i(int(cmd.ClipRect[0]), int(cmd.ClipRect[1])));
            RSMgr->SetSRGBWriteEnabled(texture->GetSRGBEnabled());

            const bool invalidateShaderConstants = cmd.Texture != m_hFontTexture || HLSL::UI_Texture2D != m_hFontTexture || HLSL::UIParams->TextureSwitch[0] != 2;

            RSMgr->SetColorBlendEnabled(cmd.Texture == m_hFontTexture || !m_bOpaqueImages);

            switch (texture->GetTextureType())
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
