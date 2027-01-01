#include "stdafx.h"

#include <glm/gtc/type_ptr.hpp>

#include <SynesthesiaFramework/render/ShaderTypes.h>

namespace HLSL
{
    #include "SynesthesiaFramework/Common.hlsli"
}

namespace
{
    const size_t RegisterSize = 4 * sizeof(float);
}

TEST(ShaderTypesTest, NumbersAndVectorsFillARegister)
{
    struct Constants
    {
        HLSL::GPU_float Number;
        HLSL::GPU_bool Switch;
        HLSL::GPU_float2 Vectors[2];
        HLSL::GPU_int3 Vector;
        HLSL::GPU_float4 Last;
    } constants;
    ASSERT_EQ(sizeof(constants), 6 * RegisterSize);

    constants.Number = 1.5f;
    constants.Number += 1.f;
    constants.Switch = true;
    constants.Vectors[1] = glm::vec2(3.f, 4.f);
    constants.Vector = glm::vec3(5.f, 6.f, 7.f);
    constants.Last = glm::vec4(8.f);

    const float expected[] =
    {
        2.5f, 0.f, 0.f, 0.f,
        1.f, 0.f, 0.f, 0.f,
        0.f, 0.f, 0.f, 0.f,
        3.f, 4.f, 0.f, 0.f,
        5.f, 6.f, 7.f, 0.f,
        8.f, 8.f, 8.f, 8.f
    };
    const unsigned int used[] = { 1, 1, 2, 2, 3, 4 }; // the rest of a register can have any value
    for (unsigned int i = 0; i < 6; i++)
        for (unsigned int j = 0; j < used[i]; j++)
            EXPECT_EQ(((const float*)&constants)[i * 4 + j], expected[i * 4 + j]) << "register " << i << ", component " << j;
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
    HLSL::GPU_float3x3 matrix = glm::mat3x4(glm::mat3(
        1.f, 2.f, 3.f,
        4.f, 5.f, 6.f,
        7.f, 8.f, 9.f));

    const float* const registers = glm::value_ptr(matrix);
    for (unsigned int column = 0; column < 3; column++)
        for (unsigned int row = 0; row < 3; row++)
            EXPECT_EQ(registers[column * 4 + row], (float)(column * 3 + row + 1)) << "row " << row << ", column " << column;
}
