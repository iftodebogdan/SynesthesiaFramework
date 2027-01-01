#include "stdafx.h"

using namespace gmtl;
namespace HLSL
{
    #include "SynesthesiaFramework/Common.hlsli"
}

namespace
{
    const size_t RegisterSize = 4 * sizeof(float);
}

TEST(ShaderTypesTest, MatrixHasOneRegisterPerColumn)
{
    EXPECT_EQ(sizeof(HLSL::GPU_float4x4), 4 * RegisterSize);
    EXPECT_EQ(sizeof(HLSL::GPU_float3x3), 3 * RegisterSize);
    EXPECT_EQ(sizeof(HLSL::GPU_float2x3), 3 * RegisterSize);
    EXPECT_EQ(sizeof(HLSL::GPU_float3x2), 2 * RegisterSize);
    EXPECT_EQ(sizeof(HLSL::GPU_float4x1), 1 * RegisterSize);
    EXPECT_EQ(sizeof(HLSL::GPU_float1x4), 4 * RegisterSize);
}

TEST(ShaderTypesTest, ColumnsAreWhereShadersReadThem)
{
    Matrix33f source;
    source.set(
        1.f, 2.f, 3.f,
        4.f, 5.f, 6.f,
        7.f, 8.f, 9.f);
    HLSL::GPU_float3x3 matrix;
    matrix = source;

    const float* const registers = matrix.getData();
    for (unsigned int row = 0; row < 3; row++)
        for (unsigned int column = 0; column < 3; column++)
            EXPECT_EQ(registers[column * 4 + row], source(row, column)) << "row " << row << ", column " << column;
}
