/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   ResourceDefinitions.h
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

#ifndef RESOURCE_DEFINITIONS_H_
#define RESOURCE_DEFINITIONS_H_

// Macros for creating render resources. Include this in exactly one translation unit
// of the application, before including the shaders' .hlsl files (which then create
// their textures and constant buffers). The macros in ResourceDeclarations.h declare
// the same resources for everyone else.

#include <typeinfo>
#include <AppFramework/RenderResource.h>
#include <AppFramework/ArtistParameter.h>

#define CONCAT2(x, y) x##y
#define CONCAT(x, y) CONCAT2(x, y)
#define CREATE_UNIQUE_NAME CONCAT(ArtistParam, __COUNTER__)
#define EXPAND( x ) x

#define SHADER_CONSTANT_WITH_INITIALIZE(Name, Type, Val) AppFramework::ShaderConstantTemplate<Type> Name(#Name, Val)
#define SHADER_CONSTANT_NO_INITIALIZE(Name, Type) AppFramework::ShaderConstantTemplate<Type> Name(#Name)
#define INFER_SHADER_CONSTANT_FUNC(_1, _2, _3, Func, ...) Func

#define STATIC_RENDER_TARGET unsigned int
#define DYNAMIC_RENDER_TARGET float

#define RENDER_TARGET_FUNC_ONE(Name, RT0, Width, Height, DepthFormat, RTType) AppFramework::RenderTarget Name(#Name, 1, RT0, Synesthesia3D::PF_NONE, Synesthesia3D::PF_NONE, Synesthesia3D::PF_NONE, (RTType)Width, (RTType)Height, DepthFormat)
#define RENDER_TARGET_FUNC_TWO(Name, RT0, RT1, Width, Height, DepthFormat, RTType) AppFramework::RenderTarget Name(#Name, 2, RT0, RT1, Synesthesia3D::PF_NONE, Synesthesia3D::PF_NONE, (RTType)Width, (RTType)Height, DepthFormat)
#define RENDER_TARGET_FUNC_THREE(Name, RT0, RT1, RT2, Width, Height, DepthFormat, RTType) AppFramework::RenderTarget Name(#Name, 3, RT0, RT1, RT2, Synesthesia3D::PF_NONE, (RTType)Width, (RTType)Height, DepthFormat)
#define RENDER_TARGET_FUNC_FOUR(Name, RT0, RT1, RT2, RT3, Width, Height, DepthFormat, RTType) AppFramework::RenderTarget Name(#Name, 4, RT0, RT1, RT2, RT3, (RTType)Width, (RTType)Height, DepthFormat)
#define INFER_RENDER_TARGET_FUNC(_1, _2, _3, _4, _5, _6, _7, _8, Func, ...) Func

#define CREATE_MODEL_OBJECT(Name, Filepath) AppFramework::Model Name(Filepath)
#define CREATE_TEXTURE_OBJECT(Name, Filepath) AppFramework::Texture Name(Filepath)
#define CREATE_SHADER_OBJECT(Name, Filepath) AppFramework::Shader Name(Filepath)
#define CREATE_SHADER_CONSTANT_OBJECT(... /* Name, Type, Val[opt] */) EXPAND(EXPAND(INFER_SHADER_CONSTANT_FUNC(__VA_ARGS__, SHADER_CONSTANT_WITH_INITIALIZE, SHADER_CONSTANT_NO_INITIALIZE))(__VA_ARGS__));
#define CREATE_STATIC_RENDER_TARGET_OBJECT(... /* Name, RT0, RT1[opt], RT2[opt], RT3[opt], Width, Height, DepthFormat */) EXPAND(EXPAND(INFER_RENDER_TARGET_FUNC(__VA_ARGS__, RENDER_TARGET_FUNC_FOUR, RENDER_TARGET_FUNC_THREE, RENDER_TARGET_FUNC_TWO, RENDER_TARGET_FUNC_ONE))(__VA_ARGS__, STATIC_RENDER_TARGET))
#define CREATE_DYNAMIC_RENDER_TARGET_OBJECT(... /* Name, RT0, RT1[opt], RT2[opt], RT3[opt], WidthRatio, HeightRatio, DepthFormat */) EXPAND(EXPAND(INFER_RENDER_TARGET_FUNC(__VA_ARGS__, RENDER_TARGET_FUNC_FOUR, RENDER_TARGET_FUNC_THREE, RENDER_TARGET_FUNC_TWO, RENDER_TARGET_FUNC_ONE))(__VA_ARGS__, DYNAMIC_RENDER_TARGET))

#define CREATE_ARTIST_PARAMETER_OBJECT(Name, Desc, Category, Param, StepVal, DefaultVal) AppFramework::ArtistParameter CREATE_UNIQUE_NAME (Name, Desc, Category, & Param, nullptr, StepVal, typeid(Param).hash_code(), DefaultVal)
#define CREATE_ARTIST_BOOLPARAM_OBJECT(Name, Desc, Category, Param, DefaultVal) CREATE_ARTIST_PARAMETER_OBJECT(Name, Desc, Category, Param, 1.f, DefaultVal)
#define CREATE_ARTIST_DROPDOWN_OBJECT(Name, Desc, Category, ItemList, SelectedItemIdx) AppFramework::ArtistParameter CREATE_UNIQUE_NAME (Name, Desc, Category, & ItemList, & SelectedItemIdx, 0.f, AppFramework::ArtistParameter::GetDropdownTypeHash(), 0.f)

// These are also what the shaders use to declare their textures and constant buffers
#define TEXTURE_1D_RESOURCE(textureName) CREATE_SHADER_CONSTANT_OBJECT(textureName, Synesthesia3D::s3dSampler1D)
#define TEXTURE_2D_RESOURCE(textureName) CREATE_SHADER_CONSTANT_OBJECT(textureName, Synesthesia3D::s3dSampler2D)
#define TEXTURE_3D_RESOURCE(textureName) CREATE_SHADER_CONSTANT_OBJECT(textureName, Synesthesia3D::s3dSampler3D)
#define TEXTURE_CUBE_RESOURCE(textureName) CREATE_SHADER_CONSTANT_OBJECT(textureName, Synesthesia3D::s3dSamplerCUBE)
#define CBUFFER_RESOURCE(CBUFFER_NAME, CBUFFER_BODY) \
struct CBUFFER_NAME##ConstantTable \
{ \
    CBUFFER_BODY \
}; \
CREATE_SHADER_CONSTANT_OBJECT(CBUFFER_NAME##Params, CBUFFER_NAME##ConstantTable)

#endif // RESOURCE_DEFINITIONS_H_
