#pragma once

// Macros for declaring render resources in a header, so that they can be used from
// any translation unit. The matching macros in ResourceDefinitions.h create the
// actual objects, in exactly one translation unit of the application.
//
// Shader textures and constants are the exception: the macros below create them
// directly, so any translation unit can include a shader's .hlsl file.

#include <SynesthesiaFramework/render/RenderResource.h>

#define CREATE_MODEL_HANDLE(NAME) extern SynesthesiaFramework::Model NAME
#define CREATE_TEXTURE_HANDLE(NAME) extern SynesthesiaFramework::Texture NAME
#define CREATE_SHADER_HANDLE(NAME) extern SynesthesiaFramework::Shader NAME
#define CREATE_RENDER_TARGET_HANDLE(NAME) extern SynesthesiaFramework::RenderTarget NAME
#define SWAP_RENDER_TARGET_HANDLES(RT1, RT2) { SynesthesiaFramework::RenderTarget* const TEMP = RT1; RT1 = RT2; RT2 = TEMP; }

namespace SynesthesiaFramework
{
    // Holds one shader texture or constant, shared by every translation unit that includes
    // the shader. A class template's members can be defined in a header and the linker keeps
    // a single copy (C++14's equivalent of an inline variable). The object is created on first
    // use, so it's ready even when another global's constructor uses it.
    template <typename Tag, typename T>
    struct ShaderResource
    {
        static ShaderConstantTemplate<T>& Get()
        {
            static ShaderConstantTemplate<T> instance(Tag::Name());
            return instance;
        }
    };
}

#define SHADER_RESOURCE(NAME, TYPE) \
struct NAME##Tag { static const char* Name() { return #NAME; } }; \
static SynesthesiaFramework::ShaderConstantTemplate<TYPE>& NAME = SynesthesiaFramework::ShaderResource<NAME##Tag, TYPE>::Get()

// These are also what the shaders use to declare their textures and constant buffers
#define TEXTURE_1D_RESOURCE(TEX_NAME) SHADER_RESOURCE(TEX_NAME, Synesthesia3D::s3dSampler1D)
#define TEXTURE_2D_RESOURCE(TEX_NAME) SHADER_RESOURCE(TEX_NAME, Synesthesia3D::s3dSampler2D)
#define TEXTURE_3D_RESOURCE(TEX_NAME) SHADER_RESOURCE(TEX_NAME, Synesthesia3D::s3dSampler3D)
#define TEXTURE_CUBE_RESOURCE(TEX_NAME) SHADER_RESOURCE(TEX_NAME, Synesthesia3D::s3dSamplerCUBE)
#define CBUFFER_RESOURCE(CBUFFER_NAME, CBUFFER_BODY) \
struct CBUFFER_NAME##ConstantTable \
{ \
    CBUFFER_BODY \
}; \
SHADER_RESOURCE(CBUFFER_NAME##Params, CBUFFER_NAME##ConstantTable)
