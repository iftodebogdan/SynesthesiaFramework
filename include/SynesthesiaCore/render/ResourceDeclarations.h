/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   ResourceDeclarations.h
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

#ifndef RESOURCE_DECLARATIONS_H_
#define RESOURCE_DECLARATIONS_H_

// Macros for declaring render resources in a header, so that they can be used from
// any translation unit. The matching macros in ResourceDefinitions.h create the
// actual objects, in exactly one translation unit of the application.
//
// Shader textures and constants are the exception: the macros below create them
// directly, so any translation unit can include a shader's .hlsl file.

#include <SynesthesiaCore/render/RenderResource.h>

#define CREATE_MODEL_HANDLE(NAME) extern SynesthesiaCore::Model NAME
#define CREATE_TEXTURE_HANDLE(NAME) extern SynesthesiaCore::Texture NAME
#define CREATE_SHADER_HANDLE(NAME) extern SynesthesiaCore::Shader NAME
#define CREATE_RENDER_TARGET_HANDLE(NAME) extern SynesthesiaCore::RenderTarget NAME
#define SWAP_RENDER_TARGET_HANDLES(RT1, RT2) { SynesthesiaCore::RenderTarget* const TEMP = RT1; RT1 = RT2; RT2 = TEMP; }

namespace SynesthesiaCore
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
static SynesthesiaCore::ShaderConstantTemplate<TYPE>& NAME = SynesthesiaCore::ShaderResource<NAME##Tag, TYPE>::Get()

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

#endif // RESOURCE_DECLARATIONS_H_
