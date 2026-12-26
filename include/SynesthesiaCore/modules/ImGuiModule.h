#pragma once

#include <vector>

#include <gmtl/gmtl.h>

#include <Synesthesia3D/ResourceData.h>

#include <SynesthesiaCore/modules/Module.h>

namespace Synesthesia3D
{
    class Texture;
    class VertexFormat;
    class IndexBuffer;
    class VertexBuffer;
}

namespace gainput
{
    class InputDeviceMouse;
    class InputDeviceKeyboard;
}

namespace SynesthesiaCore
{
    // Adds an ImGui user interface
    class ImGuiModule : public Module
    {
    public:
        ImGuiModule(App& app);

        // Whether the UI is using the user's input
        const bool HasFocus() const { return m_bHasFocus; }

        // One frame of the UI is built between these two calls. The application
        // decides when to call them and when to draw the result.
        void BeginUI();
        void EndUI();

        // Draws to the active render target and restores the render states it changes
        void DrawUI();

        // Converts a texture to the ID that ImGui::Image() expects
        static void* GetTextureID(const Synesthesia3D::Handle<Synesthesia3D::Texture> texture) { return (void*)(uintptr_t)texture.nValue; }

        // Selects which part of a texture ImGui::Image() shows, and whether to ignore its alpha
        // channel. Applies to every image in the UI.
        void SetTextureView(const unsigned int mipLevel, const unsigned int cubeFace, const float depthSlice, const bool bOpaque);

    protected:
        bool Init() override;
        void OnResourcesLoaded() override;
        void Update(const float fDeltaTime) override;
        void Release() override;

    private:
        void AllocateResources();
        void ReleaseResources();
        void UpdateImGuiInput();
        void UpdateBuffers();

        bool m_bHasFocus;
        bool m_bOpaqueImages;

        // Input devices
        gainput::InputDeviceKeyboard* m_pKeyboardDevice;
        gainput::InputDeviceMouse* m_pMouseDevice;

        struct DrawCommand
        {
            gmtl::Vec4f ClipRect;
            unsigned int ElemCount;
            Synesthesia3D::Handle<Synesthesia3D::Texture> Texture;
        };

        struct DrawCommandList
        {
            int VtxBufferSize;
            std::vector<DrawCommand> DrawCmd;
        };

        // Buffering should be handled internally via BU_DYNAMIC vertex and index buffers and BL_WRITE_ONLY locking
        static const unsigned int BufferCount = 1;

        // Geometry resource data
        unsigned int m_nCurrBufferIdx;
        Synesthesia3D::Handle<Synesthesia3D::VertexFormat> m_hVf[BufferCount];
        Synesthesia3D::VertexFormat* m_pVf[BufferCount];
        Synesthesia3D::Handle<Synesthesia3D::IndexBuffer> m_hIb[BufferCount];
        Synesthesia3D::IndexBuffer* m_pIb[BufferCount];
        Synesthesia3D::Handle<Synesthesia3D::VertexBuffer> m_hVb[BufferCount];
        Synesthesia3D::VertexBuffer* m_pVb[BufferCount];

        // Draw data
        std::vector<DrawCommandList> m_arrDrawData[BufferCount];

        // Font texture data
        Synesthesia3D::Texture* m_pFontTexture;
        Synesthesia3D::Handle<Synesthesia3D::Texture> m_hFontTexture;

        // Placeholder textures
        Synesthesia3D::s3dSampler m_hDummyTex1D;
        Synesthesia3D::s3dSampler m_hDummyTex3D;
        Synesthesia3D::s3dSampler m_hDummyTexCube;
    };
}
