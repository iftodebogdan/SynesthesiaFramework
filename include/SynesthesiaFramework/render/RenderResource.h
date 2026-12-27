#pragma once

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

#include <SynesthesiaFramework/utils/ThreadSafeList.h>

namespace SynesthesiaFramework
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
        const bool HasFailed() { return bHasFailed; }
        // Returns false if the initialization failed
        const bool WaitUntilInitialized()
        {
            while (!bIsInitialized && !bHasFailed)
                std::this_thread::yield();
            return bIsInitialized;
        }
        virtual const bool Init();
        virtual void Free();

        // A function-local static, so that it is ready to use no matter in what order the
        // resource objects of the application and the framework get constructed
        static ThreadSafeList<RenderResource*>& GetResourceList();

    protected:
        RenderResource(const char* filePath, ResourceType resType);
        virtual ~RenderResource();

        virtual void operator= (const RenderResource& lhs) { assert(0); }

        std::string     szDesc;
        ResourceType    eResType;

        std::atomic<bool>   bHasStartedInitialization{ false };
        std::atomic<bool>   bIsInitialized{ false };
        std::atomic<bool>   bHasFailed{ false };
    };

    class Model : public RenderResource
    {
    public:
        Model(const char* filePath);
        ~Model();

        Synesthesia3D::Model* const     GetModel() { return pModel; }
        const Synesthesia3D::Handle<Synesthesia3D::Texture> GetTexture(const Synesthesia3D::Model::TextureDesc::TextureType texType, const unsigned int nMatIdx) { return TextureLUT[texType][nMatIdx]; }

        const bool Init();
        void Free();

    protected:
        void operator= (const Model& lhs) { assert(0); }

        Synesthesia3D::Model*                           pModel;
        Synesthesia3D::Handle<Synesthesia3D::Model>     hModel;

        // A lookup table for textures (faster than searching everytime by its file name when setting materials)
        // Usage: Texture = TextureLUT[TextureType][MaterialIndex]
        std::vector<Synesthesia3D::Handle<Synesthesia3D::Texture>> TextureLUT[Synesthesia3D::Model::TextureDesc::TT_UNKNOWN];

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
        const Synesthesia3D::Handle<Synesthesia3D::Texture> GetHandle() const { return hTexture; }

        const char* GetFilePath() { return szDesc.c_str(); }

    protected:
        void operator= (const Texture& lhs) { assert(0); }

        Synesthesia3D::Texture* pTexture;
        Synesthesia3D::Handle<Synesthesia3D::Texture> hTexture;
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
    inline void ShaderConstantTemplate<Synesthesia3D::s3dSampler>::operator=(const Texture* tex)
    {
        currentValue = tex ? tex->GetHandle() : Synesthesia3D::NullHandle;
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

        Synesthesia3D::ShaderProgram*                           pVertexShaderProg;
        Synesthesia3D::Handle<Synesthesia3D::ShaderProgram>     hVertexShaderProg;
        Synesthesia3D::ShaderProgram*                           pPixelShaderProg;
        Synesthesia3D::Handle<Synesthesia3D::ShaderProgram>     hPixelShaderProg;

        Synesthesia3D::ShaderInput*                             pVertexShaderInput;
        Synesthesia3D::Handle<Synesthesia3D::ShaderInput>       hVertexShaderInput;
        Synesthesia3D::ShaderInput*                             pPixelShaderInput;
        Synesthesia3D::Handle<Synesthesia3D::ShaderInput>       hPixelShaderInput;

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
        Synesthesia3D::Handle<Synesthesia3D::RenderTarget> hRenderTarget;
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

        // Mirrors Synesthesia3D's own stack of active render targets, holding the framework's objects
        static std::vector<RenderTarget*> ms_vActiveRenderTargets;
        static RenderTarget* const GetActiveRenderTarget() { return ms_vActiveRenderTargets.empty() ? nullptr : ms_vActiveRenderTargets.back(); }
        static OnChangeActiveRTFn ms_pfnOnChangeActiveRT;
    };

}
