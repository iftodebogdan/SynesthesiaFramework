#include "SynesthesiaFramework/Common.hlsli"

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
