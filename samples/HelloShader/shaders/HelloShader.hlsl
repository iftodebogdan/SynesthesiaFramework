/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   HelloShader.hlsl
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

#include "SynesthesiaCore/Common.hlsli"

CBUFFER_RESOURCE(Hello,
    GPU_float4x4 WorldViewProjMat;
);

#ifdef HLSL
struct VSOut
{
    float4  Position    :   SV_POSITION;
    float3  Color       :   TEXCOORD0;
};

// Vertex shader /////////////////////////////////////////////////
#ifdef VERTEX
void vsmain(float3 position : POSITION, out VSOut output)
{
    output.Position = mul(HelloParams.WorldViewProjMat, float4(position, 1.f));
    output.Color = position * 0.5f + 0.5f;
}
#endif // VERTEX
////////////////////////////////////////////////////////////////////

// Pixel shader ///////////////////////////////////////////////////
#ifdef PIXEL
void psmain(VSOut input, out float4 color : SV_TARGET)
{
    color = float4(input.Color, 1.f);
}
#endif // PIXEL
////////////////////////////////////////////////////////////////////
#endif // HLSL
