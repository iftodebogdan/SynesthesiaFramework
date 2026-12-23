/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   RenderResource.h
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

#ifndef RENDER_RESOURCE_H_
#define RENDER_RESOURCE_H_

#include <string>
#include <vector>
#include <atomic>
#include <thread>
#include <assert.h>

#include <gmtl/gmtl.h>

#include <Synesthesia3D/ResourceData.h>
#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ResourceManager.h>
#include <Synesthesia3D/Texture.h>
namespace Synesthesia3D
{
    class ShaderProgram;
    class ShaderInput;
    class Texture;
    class RenderTarget;
}

#include <Synesthesia3D/utils/ThreadSafeList.h>

namespace SynesthesiaCore
{
    class Texture;

    class RenderResource
    {
    public:
        enum ResourceType
        {
            RES_NONE = 0,
            RES_MODEL,
            RES_SHADER,
            RES_SHADER_CONSTANT,
            RES_TEXTURE,
            RES_RENDERTARGET,

            // Clients can define their own resource types, starting from this value.
            // They also override GetResourceTypeName() to describe them.
            RES_CLIENT_BEGIN
        };

        static const unsigned int GetResourceCountByType(const ResourceType type);

        static void InitAllResources();
        static void InitAllResourcesOfType(const ResourceType type);
        static void InitAllModels();
        static void InitAllTextures();
        static void InitAllShaders();
        static void InitAllRenderTargets();

        static void FreeAll();

        const char* GetDesc() const { return szDesc.c_str(); }
        const ResourceType GetResourceType() { return eResType; }
        virtual const char* GetResourceTypeName() const;

        const bool IsInitialized() { return bIsInitialized; }
        const bool HasStartedInitialization() { return bHasStartedInitialization; }
        void WaitUntilInitialized() { while(!bIsInitialized) std::this_thread::yield(); }
        virtual const bool Init();
        virtual void Free();

        // A function-local static, so that it is ready to use no matter in what order the
        // resource objects of the application and the framework get constructed
        static Synesthesia3D::ThreadSafeList<RenderResource*>& GetResourceList();

    protected:
        RenderResource(const char* filePath, ResourceType resType);
        virtual ~RenderResource();

        virtual void operator= (const RenderResource& lhs) { assert(0); }

        std::string     szDesc;
        ResourceType    eResType;

        std::atomic<bool>   bHasStartedInitialization{ false };
        std::atomic<bool>   bIsInitialized{ false };
    };

    class Model : public RenderResource
    {
    public:
        Model(const char* filePath);
        ~Model();

        Synesthesia3D::Model* const     GetModel() { return pModel; }
        const unsigned int  GetTexture(const Synesthesia3D::Model::TextureDesc::TextureType texType, const unsigned int nMatIdx) { return TextureLUT[texType][nMatIdx]; }

        const bool Init();
        void Free();

    protected:
        void operator= (const Model& lhs) { assert(0); }

        Synesthesia3D::Model*       pModel;
        unsigned int                nModelIdx;

        // A lookup table for textures (faster than searching everytime by its file name when setting materials)
        // Usage: TextureIndex = TextureLUT[TextureType][MaterialIndex]
        std::vector<unsigned int>   TextureLUT[Synesthesia3D::Model::TextureDesc::TT_UNKNOWN];

        // The model's own textures, created by Init() and deleted by Free()
        std::vector<Texture*>       TextureList;
    };

    class Texture : public RenderResource
    {
    public:
        Texture(const char* filePath);

        // Resources that own textures (e.g. models or materials) initialize and free them directly
        const bool Init();
        void Free();

        Synesthesia3D::Texture* const       GetTexture() { return pTexture; }
        const unsigned int  GetTextureIndex() const { return nTexIdx; }

        const char* GetFilePath() { return szDesc.c_str(); }

    protected:
        void operator= (const Texture& lhs) { assert(0); }

        Synesthesia3D::Texture* pTexture;
        unsigned int nTexIdx;
    };

    template<class T>
    class ShaderConstantTemplate : public RenderResource
    {
    public:
        ShaderConstantTemplate(const char* name, T defaultVal)
            : RenderResource(name, RES_SHADER_CONSTANT)
        {
            currentValue = defaultVal;
            bHasStartedInitialization = true;
            bIsInitialized = true;
        }

        ShaderConstantTemplate(const char* name)
            : RenderResource(name, RES_SHADER_CONSTANT)
        {
            bHasStartedInitialization = true;
            bIsInitialized = true;
        }

        const char* GetName() { return szDesc.c_str(); }

        T& GetCurrentValue() { return currentValue; }

        void operator=(const T& value) { currentValue = value; }
        void operator= (const ShaderConstantTemplate& lhs) { currentValue = lhs.currentValue; }
        void operator=(const Synesthesia3D::Texture* tex) { assert(0); }
        void operator=(const Synesthesia3D::Texture& tex) { assert(0); }
        void operator=(const Texture* tex) { assert(0); }
        void operator=(const Texture& tex) { assert(0); }

        operator T&() { return currentValue; }

        template<class T>
        T& operator [] (const int idx) { return currentValue[idx]; }

        template<class DATA_TYPE, unsigned SIZE>
        gmtl::Vec<DATA_TYPE, SIZE> operator * (const gmtl::Vec<DATA_TYPE, SIZE>& rhs) { return currentValue * rhs; }

        T* const operator->() { return &currentValue; }

    protected:
        T       currentValue;

        template<class T>
        friend T operator * (const T& lhs, const ShaderConstantTemplate<T>& rhs);

        template<class T>
        friend T operator * (const ShaderConstantTemplate<T>& lhs, const T& rhs);

        template<class T, class U>
        friend T operator * (const ShaderConstantTemplate<T>& lhs, const ShaderConstantTemplate<U>& rhs);

        template<class DATA_TYPE, unsigned SIZE>
        friend gmtl::Vec<DATA_TYPE, SIZE> operator * (const gmtl::Vec<DATA_TYPE, SIZE>& lhs, ShaderConstantTemplate<T>& rhs);
    };

    template<>
    inline void ShaderConstantTemplate<Synesthesia3D::s3dSampler>::operator=(const Synesthesia3D::Texture* tex)
    {
        const Synesthesia3D::ResourceManager* const resMan = Synesthesia3D::Renderer::GetInstance()->GetResourceManager();
        const unsigned int texCount = resMan->GetTextureCount();
        currentValue = ~0u;
        for (unsigned int i = 0; i < texCount; i++)
        {
            if (resMan->GetTexture(i) == tex)
            {
                currentValue = i;
                break;
            }
        }
    }

    template<>
    inline void ShaderConstantTemplate<Synesthesia3D::s3dSampler>::operator=(const Synesthesia3D::Texture& tex)
    {
        operator=(&tex);
    }

    template<>
    inline void ShaderConstantTemplate<Synesthesia3D::s3dSampler>::operator=(const Texture* tex)
    {
        currentValue = tex ? tex->GetTextureIndex() : ~0u;
    }

    template<>
    inline void ShaderConstantTemplate<Synesthesia3D::s3dSampler>::operator=(const Texture& tex)
    {
        operator=(&tex);
    }

    template<class T>
    T operator * (const T& lhs, const ShaderConstantTemplate<T>& rhs) { return lhs * rhs.currentValue; }

    template<class T>
    T operator * (const ShaderConstantTemplate<T>& lhs, const T& rhs) { return lhs.currentValue * rhs; }

    template<class T, class U>
    T operator * (const ShaderConstantTemplate<T>& lhs, const ShaderConstantTemplate<U>& rhs) { return lhs.currentValue * rhs.currentValue; }

    template<class DATA_TYPE, unsigned SIZE, class T>
    gmtl::Vec<DATA_TYPE, SIZE> operator * (const gmtl::Vec<DATA_TYPE, SIZE>& lhs, ShaderConstantTemplate<T>& rhs) { return lhs * rhs.currentValue; }

    class Shader : public RenderResource
    {
    public:
        Shader(const char* filePath);

        void Enable();
        void Disable();
        void CommitShaderInputs();

        const bool Init();
        void Free();

    protected:
        struct ShaderConstantInstance
        {
            RenderResource*                     pShaderConstantTemplate;
            unsigned int                        nShaderConstantHandle;
            Synesthesia3D::ShaderProgramType    eShaderType;
            Synesthesia3D::InputType            eConstantType;
            unsigned int                        nNumRows;
            unsigned int                        nNumColumns;
            unsigned int                        nNumArrayElem;
        };

        void CommitShaderInputsInternal();

        void operator= (const Shader& lhs) { assert(0); }

        Synesthesia3D::ShaderProgram*   pVertexShaderProg;
        unsigned int                    nVertexShaderProgIdx;
        Synesthesia3D::ShaderProgram*   pPixelShaderProg;
        unsigned int                    nPixelShaderProgIdx;

        Synesthesia3D::ShaderInput*     pVertexShaderInput;
        unsigned int                    nVertexShaderInputIdx;
        Synesthesia3D::ShaderInput*     pPixelShaderInput;
        unsigned int                    nPixelShaderInputIdx;

        std::vector<ShaderConstantInstance> arrConstantList;
    };

    class RenderTarget : public RenderResource
    {
    public:
        RenderTarget(const char* name, const unsigned int targetCount,
            Synesthesia3D::PixelFormat pixelFormatRT0, Synesthesia3D::PixelFormat pixelFormatRT1,
            Synesthesia3D::PixelFormat pixelFormatRT2, Synesthesia3D::PixelFormat pixelFormatRT3,
            const float widthRatio, const float heightRatio,
            Synesthesia3D::PixelFormat depthStencilFormat);
        RenderTarget(const char* name, const unsigned int targetCount,
            Synesthesia3D::PixelFormat pixelFormatRT0, Synesthesia3D::PixelFormat pixelFormatRT1,
            Synesthesia3D::PixelFormat pixelFormatRT2, Synesthesia3D::PixelFormat pixelFormatRT3,
            const unsigned int width, const unsigned int height,
            Synesthesia3D::PixelFormat depthStencilFormat);

        void Enable();
        void Disable();

        // Optional notification that Enable() or Disable() has changed the active render target.
        // A null pointer stands for the back buffer.
        typedef void (*OnChangeActiveRTFn)(RenderTarget* const pNewTarget, RenderTarget* const pOldTarget);
        static void SetOnChangeActiveRenderTarget(const OnChangeActiveRTFn pfnCallback) { ms_pfnOnChangeActiveRT = pfnCallback; }

        Synesthesia3D::RenderTarget* const GetRenderTarget() { return pRenderTarget; }

        const bool Init();
        void Free();

    protected:
        void operator= (const RenderTarget& lhs) { assert(0); }

        Synesthesia3D::RenderTarget*    pRenderTarget;
        unsigned int nRenderTargetIdx;
        unsigned int nTargetCount;
        Synesthesia3D::PixelFormat ePixelFormatRT0;
        Synesthesia3D::PixelFormat ePixelFormatRT1;
        Synesthesia3D::PixelFormat ePixelFormatRT2;
        Synesthesia3D::PixelFormat ePixelFormatRT3;
        unsigned int nWidth;
        unsigned int nHeight;
        float widthRatio;
        float heightRatio;
        Synesthesia3D::PixelFormat eDepthStencilFormat;
        bool bIsDynamic;

        // Mirrors the engine's own stack of active render targets, holding the framework's objects
        static std::vector<RenderTarget*> ms_vActiveRenderTargets;
        static RenderTarget* const GetActiveRenderTarget() { return ms_vActiveRenderTargets.empty() ? nullptr : ms_vActiveRenderTargets.back(); }
        static OnChangeActiveRTFn ms_pfnOnChangeActiveRT;
    };

}
#endif