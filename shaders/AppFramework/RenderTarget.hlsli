/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   RenderTarget.hlsli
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

#ifndef RENDER_TARGET_HLSLI_
#define RENDER_TARGET_HLSLI_

#include "AppFramework/Common.hlsli"

// The framework keeps this constant up to date: it holds the inverse of the size, in pixels,
// of the render target that is currently active.
// Applications only get the HLSL side of it. The C++ side is created by the framework itself
// (APPFRAMEWORK_INTERNAL), so that it exists only once.
#if defined(HLSL) || defined(APPFRAMEWORK_INTERNAL)
CBUFFER_RESOURCE(RenderTarget,
    GPU_float2 RenderTargetInvSize;
);
#endif

#ifdef HLSL

//////////////////////////////////////////////////////////////////////////////
// Fix for D3D9 half-pixel offset. Easier to manage and matches other APIs. //
// https://aras-p.info/blog/2016/04/08/solving-dx9-half-pixel-offset/       //
//////////////////////////////////////////////////////////////////////////////
void PatchVSOutputPositionForHalfPixelOffset(inout float4 vsOutPos)
{
#if defined(D3D9) && defined(VERTEX)
    vsOutPos.xy += float2(-1.f, 1.f) * RenderTargetParams.RenderTargetInvSize * vsOutPos.w;
#endif
}

#endif // HLSL
#endif // RENDER_TARGET_HLSLI_
