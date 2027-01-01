#ifndef COMMON_HLSLI_
#define COMMON_HLSLI_

// This only fixes IntelliSense. The defines are ignored by both CPP and HLSL code.
// They ARE defined however depending on proper context via shader compiler options.
#ifdef __INTELLISENSE__
#ifndef WIN32
#define HLSL    // defined for HLSL code, not visible in CPP
#endif // WIN32
#define VERTEX  // defined for vertex shader HLSL code
#define PIXEL   // defined for pixel shader HLSL code
#endif // __INTELLISENSE__

#ifdef HLSL

//////////////////////////////////////////////////////////////
// Enable the unrolling of for loops, effectively trading   //
// off compile speed and shader size for runtime speed.     //
//////////////////////////////////////////////////////////////
#define ENABLE_UNROLLING (1)
#define ENABLE_LOOP (1)

#if ENABLE_UNROLLING
#define UNROLL [unroll]
#else
#define UNROLL
#endif

#if ENABLE_LOOP
#define LOOP [loop]
#else
#define LOOP
#endif



//////////////////////////////////////////////////////////////////////////////////////////////
// These types help with achieving the same memory layout between HLSL and CPP structs.     //
// They are not required if you don't use structs.                                          //
// More details in ShaderProgramD3D9::GetConstantType() in Synesthesia3D project.           //
// They are macros because Visual Studio's shader editor doesn't see through typedefs.      //
//////////////////////////////////////////////////////////////////////////////////////////////

#define GPU_bool float
#define GPU_bool1 float1
#define GPU_bool2 float2
#define GPU_bool3 float3
#define GPU_bool4 float4

#define GPU_int int
#define GPU_int1 int1
#define GPU_int2 int2
#define GPU_int4 int4
#define GPU_int3 int3

#define GPU_uint uint
#define GPU_uint1 uint1
#define GPU_uint2 uint2
#define GPU_uint4 uint4
#define GPU_uint3 uint3

#define GPU_half half
#define GPU_half1 half1
#define GPU_half2 half2
#define GPU_half3 half3
#define GPU_half4 half4

#define GPU_float float
#define GPU_float1 float1
#define GPU_float2 float2
#define GPU_float3 float3
#define GPU_float4 float4

#define GPU_double double
#define GPU_double1 double1
#define GPU_double2 double2
#define GPU_double3 double3
#define GPU_double4 double4

#define GPU_bool1x1 float1x1
#define GPU_bool1x2 float1x2
#define GPU_bool1x3 float1x3
#define GPU_bool1x4 float1x4
#define GPU_bool2x1 float2x1
#define GPU_bool2x2 float2x2
#define GPU_bool2x3 float2x3
#define GPU_bool2x4 float2x4
#define GPU_bool3x1 float3x1
#define GPU_bool3x2 float3x2
#define GPU_bool3x3 float3x3
#define GPU_bool3x4 float3x4
#define GPU_bool4x1 float4x1
#define GPU_bool4x2 float4x2
#define GPU_bool4x3 float4x3
#define GPU_bool4x4 float4x4

#define GPU_int1x1 int1x1
#define GPU_int1x2 int1x2
#define GPU_int1x3 int1x3
#define GPU_int1x4 int1x4
#define GPU_int2x1 int2x1
#define GPU_int2x2 int2x2
#define GPU_int2x3 int2x3
#define GPU_int2x4 int2x4
#define GPU_int3x1 int3x1
#define GPU_int3x2 int3x2
#define GPU_int3x3 int3x3
#define GPU_int3x4 int3x4
#define GPU_int4x1 int4x1
#define GPU_int4x2 int4x2
#define GPU_int4x3 int4x3
#define GPU_int4x4 int4x4

#define GPU_uint1x1 uint1x1
#define GPU_uint1x2 uint1x2
#define GPU_uint1x3 uint1x3
#define GPU_uint1x4 uint1x4
#define GPU_uint2x1 uint2x1
#define GPU_uint2x2 uint2x2
#define GPU_uint2x3 uint2x3
#define GPU_uint2x4 uint2x4
#define GPU_uint3x1 uint3x1
#define GPU_uint3x2 uint3x2
#define GPU_uint3x3 uint3x3
#define GPU_uint3x4 uint3x4
#define GPU_uint4x1 uint4x1
#define GPU_uint4x2 uint4x2
#define GPU_uint4x3 uint4x3
#define GPU_uint4x4 uint4x4

#define GPU_half1x1 half1x1
#define GPU_half1x2 half1x2
#define GPU_half1x3 half1x3
#define GPU_half1x4 half1x4
#define GPU_half2x1 half2x1
#define GPU_half2x2 half2x2
#define GPU_half2x3 half2x3
#define GPU_half2x4 half2x4
#define GPU_half3x1 half3x1
#define GPU_half3x2 half3x2
#define GPU_half3x3 half3x3
#define GPU_half3x4 half3x4
#define GPU_half4x1 half4x1
#define GPU_half4x2 half4x2
#define GPU_half4x3 half4x3
#define GPU_half4x4 half4x4

#define GPU_float1x1 float1x1
#define GPU_float1x2 float1x2
#define GPU_float1x3 float1x3
#define GPU_float1x4 float1x4
#define GPU_float2x1 float2x1
#define GPU_float2x2 float2x2
#define GPU_float2x3 float2x3
#define GPU_float2x4 float2x4
#define GPU_float3x1 float3x1
#define GPU_float3x2 float3x2
#define GPU_float3x3 float3x3
#define GPU_float3x4 float3x4
#define GPU_float4x1 float4x1
#define GPU_float4x2 float4x2
#define GPU_float4x3 float4x3
#define GPU_float4x4 float4x4

#define GPU_double1x1 double1x1
#define GPU_double1x2 double1x2
#define GPU_double1x3 double1x3
#define GPU_double1x4 double1x4
#define GPU_double2x1 double2x1
#define GPU_double2x2 double2x2
#define GPU_double2x3 double2x3
#define GPU_double2x4 double2x4
#define GPU_double3x1 double3x1
#define GPU_double3x2 double3x2
#define GPU_double3x3 double3x3
#define GPU_double3x4 double3x4
#define GPU_double4x1 double4x1
#define GPU_double4x2 double4x2
#define GPU_double4x3 double4x3
#define GPU_double4x4 double4x4

//////////////////////////////////////////////////////////////////////////////////////////////
// Textures. Direct3D 9 combines a texture with its sampler state (sampler2D, tex2D()),     //
// while newer graphics APIs keep them apart (Texture2D, SamplerState, Sample()). With      //
// these types and functions, a shader works on all of them:                                //
// - SampleTexture(s, coord) selects the mip level automatically.                           //
// - SampleTextureLevel(s, coord, mip) reads the given mip level.                           //
// - SampleTextureLevel0(s, coord) reads the first mip level, the one with full detail.     //
//////////////////////////////////////////////////////////////////////////////////////////////
#ifdef D3D9

typedef sampler1D   Sampler1D;
typedef sampler2D   Sampler2D;
typedef sampler3D   Sampler3D;
typedef samplerCUBE SamplerCube;

// With const parameters, this compiler calculates wrong coordinates in some loops
float4 SampleTexture(Sampler1D s, float coord)    { return tex1D(s, coord); }
float4 SampleTexture(Sampler2D s, float2 coord)   { return tex2D(s, coord); }
float4 SampleTexture(Sampler3D s, float3 coord)   { return tex3D(s, coord); }
float4 SampleTexture(SamplerCube s, float3 coord) { return texCUBE(s, coord); }

float4 SampleTextureLevel(Sampler1D s, float coord, float mip)    { return tex1Dlod(s, float4(coord, 0.f, 0.f, mip)); }
float4 SampleTextureLevel(Sampler2D s, float2 coord, float mip)   { return tex2Dlod(s, float4(coord, 0.f, mip)); }
float4 SampleTextureLevel(Sampler3D s, float3 coord, float mip)   { return tex3Dlod(s, float4(coord, mip)); }
float4 SampleTextureLevel(SamplerCube s, float3 coord, float mip) { return texCUBElod(s, float4(coord, mip)); }

#else // D3D9

// Synesthesia3D finds a texture's sampler by the names of these members
struct Sampler1D   { Texture1D   Texture; SamplerState Sampler; };
struct Sampler2D   { Texture2D   Texture; SamplerState Sampler; };
struct Sampler3D   { Texture3D   Texture; SamplerState Sampler; };
struct SamplerCube { TextureCube Texture; SamplerState Sampler; };

float4 SampleTexture(Sampler1D s, float coord)    { return s.Texture.Sample(s.Sampler, coord); }
float4 SampleTexture(Sampler2D s, float2 coord)   { return s.Texture.Sample(s.Sampler, coord); }
float4 SampleTexture(Sampler3D s, float3 coord)   { return s.Texture.Sample(s.Sampler, coord); }
float4 SampleTexture(SamplerCube s, float3 coord) { return s.Texture.Sample(s.Sampler, coord); }

float4 SampleTextureLevel(Sampler1D s, float coord, float mip)    { return s.Texture.SampleLevel(s.Sampler, coord, mip); }
float4 SampleTextureLevel(Sampler2D s, float2 coord, float mip)   { return s.Texture.SampleLevel(s.Sampler, coord, mip); }
float4 SampleTextureLevel(Sampler3D s, float3 coord, float mip)   { return s.Texture.SampleLevel(s.Sampler, coord, mip); }
float4 SampleTextureLevel(SamplerCube s, float3 coord, float mip) { return s.Texture.SampleLevel(s.Sampler, coord, mip); }

#endif // D3D9

float4 SampleTextureLevel0(Sampler1D s, float coord)    { return SampleTextureLevel(s, coord, 0.f); }
float4 SampleTextureLevel0(Sampler2D s, float2 coord)   { return SampleTextureLevel(s, coord, 0.f); }
float4 SampleTextureLevel0(Sampler3D s, float3 coord)   { return SampleTextureLevel(s, coord, 0.f); }
float4 SampleTextureLevel0(SamplerCube s, float3 coord) { return SampleTextureLevel(s, coord, 0.f); }

#define TEXTURE_1D_RESOURCE(textureName) Sampler1D textureName
#define TEXTURE_2D_RESOURCE(textureName) Sampler2D textureName
#define TEXTURE_3D_RESOURCE(textureName) Sampler3D textureName
#define TEXTURE_CUBE_RESOURCE(textureName) SamplerCube textureName
#define CBUFFER_RESOURCE(CBUFFER_NAME, CBUFFER_BODY) \
struct CBUFFER_NAME##ConstantTable \
{ \
    CBUFFER_BODY \
}; \
\
cbuffer CBUFFER_NAME##ResourceTable \
{ \
    CBUFFER_NAME##ConstantTable CBUFFER_NAME##Params; \
};

#else // HLSL

typedef Vec4f GPU_bool;
typedef Vec4f GPU_bool1;
typedef Vec4f GPU_bool2;
typedef Vec4f GPU_bool3;
typedef Vec4f GPU_bool4;

typedef Vec4f GPU_int;
typedef Vec4f GPU_int1;
typedef Vec4f GPU_int2;
typedef Vec4f GPU_int4;
typedef Vec4f GPU_int3;

typedef Vec4f GPU_uint;
typedef Vec4f GPU_uint1;
typedef Vec4f GPU_uint2;
typedef Vec4f GPU_uint4;
typedef Vec4f GPU_uint3;

typedef Vec4f GPU_half;
typedef Vec4f GPU_half1;
typedef Vec4f GPU_half2;
typedef Vec4f GPU_half3;
typedef Vec4f GPU_half4;

typedef Vec4f GPU_float;
typedef Vec4f GPU_float1;
typedef Vec4f GPU_float2;
typedef Vec4f GPU_float3;
typedef Vec4f GPU_float4;

typedef Vec4f GPU_double;
typedef Vec4f GPU_double1;
typedef Vec4f GPU_double2;
typedef Vec4f GPU_double3;
typedef Vec4f GPU_double4;

// Shaders read each column of a matrix from a register of its own, which always has 4 components
typedef Matrix<float, 4u, 1u> GPU_bool1x1;
typedef Matrix<float, 4u, 2u> GPU_bool1x2;
typedef Matrix<float, 4u, 3u> GPU_bool1x3;
typedef Matrix<float, 4u, 4u> GPU_bool1x4;
typedef Matrix<float, 4u, 1u> GPU_bool2x1;
typedef Matrix<float, 4u, 2u> GPU_bool2x2;
typedef Matrix<float, 4u, 3u> GPU_bool2x3;
typedef Matrix<float, 4u, 4u> GPU_bool2x4;
typedef Matrix<float, 4u, 1u> GPU_bool3x1;
typedef Matrix<float, 4u, 2u> GPU_bool3x2;
typedef Matrix<float, 4u, 3u> GPU_bool3x3;
typedef Matrix<float, 4u, 4u> GPU_bool3x4;
typedef Matrix<float, 4u, 1u> GPU_bool4x1;
typedef Matrix<float, 4u, 2u> GPU_bool4x2;
typedef Matrix<float, 4u, 3u> GPU_bool4x3;
typedef Matrix<float, 4u, 4u> GPU_bool4x4;

typedef Matrix<float, 4u, 1u> GPU_int1x1;
typedef Matrix<float, 4u, 2u> GPU_int1x2;
typedef Matrix<float, 4u, 3u> GPU_int1x3;
typedef Matrix<float, 4u, 4u> GPU_int1x4;
typedef Matrix<float, 4u, 1u> GPU_int2x1;
typedef Matrix<float, 4u, 2u> GPU_int2x2;
typedef Matrix<float, 4u, 3u> GPU_int2x3;
typedef Matrix<float, 4u, 4u> GPU_int2x4;
typedef Matrix<float, 4u, 1u> GPU_int3x1;
typedef Matrix<float, 4u, 2u> GPU_int3x2;
typedef Matrix<float, 4u, 3u> GPU_int3x3;
typedef Matrix<float, 4u, 4u> GPU_int3x4;
typedef Matrix<float, 4u, 1u> GPU_int4x1;
typedef Matrix<float, 4u, 2u> GPU_int4x2;
typedef Matrix<float, 4u, 3u> GPU_int4x3;
typedef Matrix<float, 4u, 4u> GPU_int4x4;

typedef Matrix<float, 4u, 1u> GPU_uint1x1;
typedef Matrix<float, 4u, 2u> GPU_uint1x2;
typedef Matrix<float, 4u, 3u> GPU_uint1x3;
typedef Matrix<float, 4u, 4u> GPU_uint1x4;
typedef Matrix<float, 4u, 1u> GPU_uint2x1;
typedef Matrix<float, 4u, 2u> GPU_uint2x2;
typedef Matrix<float, 4u, 3u> GPU_uint2x3;
typedef Matrix<float, 4u, 4u> GPU_uint2x4;
typedef Matrix<float, 4u, 1u> GPU_uint3x1;
typedef Matrix<float, 4u, 2u> GPU_uint3x2;
typedef Matrix<float, 4u, 3u> GPU_uint3x3;
typedef Matrix<float, 4u, 4u> GPU_uint3x4;
typedef Matrix<float, 4u, 1u> GPU_uint4x1;
typedef Matrix<float, 4u, 2u> GPU_uint4x2;
typedef Matrix<float, 4u, 3u> GPU_uint4x3;
typedef Matrix<float, 4u, 4u> GPU_uint4x4;

typedef Matrix<float, 4u, 1u> GPU_half1x1;
typedef Matrix<float, 4u, 2u> GPU_half1x2;
typedef Matrix<float, 4u, 3u> GPU_half1x3;
typedef Matrix<float, 4u, 4u> GPU_half1x4;
typedef Matrix<float, 4u, 1u> GPU_half2x1;
typedef Matrix<float, 4u, 2u> GPU_half2x2;
typedef Matrix<float, 4u, 3u> GPU_half2x3;
typedef Matrix<float, 4u, 4u> GPU_half2x4;
typedef Matrix<float, 4u, 1u> GPU_half3x1;
typedef Matrix<float, 4u, 2u> GPU_half3x2;
typedef Matrix<float, 4u, 3u> GPU_half3x3;
typedef Matrix<float, 4u, 4u> GPU_half3x4;
typedef Matrix<float, 4u, 1u> GPU_half4x1;
typedef Matrix<float, 4u, 2u> GPU_half4x2;
typedef Matrix<float, 4u, 3u> GPU_half4x3;
typedef Matrix<float, 4u, 4u> GPU_half4x4;

typedef Matrix<float, 4u, 1u> GPU_float1x1;
typedef Matrix<float, 4u, 2u> GPU_float1x2;
typedef Matrix<float, 4u, 3u> GPU_float1x3;
typedef Matrix<float, 4u, 4u> GPU_float1x4;
typedef Matrix<float, 4u, 1u> GPU_float2x1;
typedef Matrix<float, 4u, 2u> GPU_float2x2;
typedef Matrix<float, 4u, 3u> GPU_float2x3;
typedef Matrix<float, 4u, 4u> GPU_float2x4;
typedef Matrix<float, 4u, 1u> GPU_float3x1;
typedef Matrix<float, 4u, 2u> GPU_float3x2;
typedef Matrix<float, 4u, 3u> GPU_float3x3;
typedef Matrix<float, 4u, 4u> GPU_float3x4;
typedef Matrix<float, 4u, 1u> GPU_float4x1;
typedef Matrix<float, 4u, 2u> GPU_float4x2;
typedef Matrix<float, 4u, 3u> GPU_float4x3;
typedef Matrix<float, 4u, 4u> GPU_float4x4;

typedef Matrix<float, 4u, 1u> GPU_double1x1;
typedef Matrix<float, 4u, 2u> GPU_double1x2;
typedef Matrix<float, 4u, 3u> GPU_double1x3;
typedef Matrix<float, 4u, 4u> GPU_double1x4;
typedef Matrix<float, 4u, 1u> GPU_double2x1;
typedef Matrix<float, 4u, 2u> GPU_double2x2;
typedef Matrix<float, 4u, 3u> GPU_double2x3;
typedef Matrix<float, 4u, 4u> GPU_double2x4;
typedef Matrix<float, 4u, 1u> GPU_double3x1;
typedef Matrix<float, 4u, 2u> GPU_double3x2;
typedef Matrix<float, 4u, 3u> GPU_double3x3;
typedef Matrix<float, 4u, 4u> GPU_double3x4;
typedef Matrix<float, 4u, 1u> GPU_double4x1;
typedef Matrix<float, 4u, 2u> GPU_double4x2;
typedef Matrix<float, 4u, 3u> GPU_double4x3;
typedef Matrix<float, 4u, 4u> GPU_double4x4;
//////////////////////////////////////////////////////////////////////////////////////////////

#endif // HLSL
#endif // COMMON_HLSLI_
