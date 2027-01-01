#include "stdafx.h"

#include <SynesthesiaFramework/render/ArtistParameter.h>
#include <SynesthesiaFramework/render/ShaderTypes.h>
using namespace SynesthesiaFramework;

namespace HLSL
{
    #include "SynesthesiaFramework/Common.hlsli"
}

TEST(ArtistParameterTest, SetsTheDefaultValue)
{
    float fNumber = 0.f;
    int nNumber = 0;
    bool bSwitch = false;
    HLSL::GPU_float fConstant;
    SYN_DEFINE_ARTIST_PARAMETER("Number", "", "Test", fNumber, 0.1f, 1.5f);
    SYN_DEFINE_ARTIST_PARAMETER("Whole number", "", "Test", nNumber, 1.f, -3.f);
    SYN_DEFINE_ARTIST_BOOLPARAM("Switch", "", "Test", bSwitch, true);
    SYN_DEFINE_ARTIST_PARAMETER("Shader constant", "", "Test", fConstant, 0.1f, 7.f);

    EXPECT_EQ(1.5f, fNumber);
    EXPECT_EQ(-3, nNumber);
    EXPECT_TRUE(bSwitch);
    EXPECT_EQ(7.f, fConstant);
}

TEST(ArtistParameterTest, IsInTheListWhileItExists)
{
    const unsigned int count = ArtistParameter::GetParameterCount();
    float fFirst, fSecond, fThird;
    SYN_DEFINE_ARTIST_PARAMETER("First", "", "Test", fFirst, 0.1f, 0.f);
    {
        SYN_DEFINE_ARTIST_PARAMETER("Second", "", "Test", fSecond, 0.1f, 0.f);
        SYN_DEFINE_ARTIST_PARAMETER("Third", "", "Test", fThird, 0.1f, 0.f);
        ASSERT_EQ(count + 3, ArtistParameter::GetParameterCount());
        EXPECT_EQ("First", ArtistParameter::GetParameterByIdx(count)->GetName());
        EXPECT_EQ("Second", ArtistParameter::GetParameterByIdx(count + 1)->GetName());
        EXPECT_EQ("Third", ArtistParameter::GetParameterByIdx(count + 2)->GetName());
    }
    EXPECT_EQ(count + 1, ArtistParameter::GetParameterCount());
    EXPECT_EQ(nullptr, ArtistParameter::GetParameterByIdx(count + 1));
}

TEST(ArtistParameterTest, ChangesTheVariable)
{
    int nNumber = 0;
    ArtistParameter parameter("Whole number", "What it does", "Test", &nNumber, nullptr, 2.f, typeid(nNumber).hash_code(), 5.f);
    EXPECT_EQ(ArtistParameter::APDT_INT, parameter.GetDataType());
    EXPECT_EQ("What it does", parameter.GetDescription());
    EXPECT_EQ("Test", parameter.GetCategoryName());
    EXPECT_EQ(2.f, parameter.GetStepValue());
    EXPECT_EQ(5.f, parameter.GetDefaultValue());

    parameter.GetParameterAsInt() = 8;
    EXPECT_EQ(8, nNumber);
}

static bool GetItem(void*, int index, const char** text)
{
    static const char* const arrItems[] = { "Low", "High" };
    if (index >= 2)
        return false;
    *text = arrItems[index];
    return true;
}

TEST(ArtistParameterTest, DropdownListsItsItems)
{
    int nSelected = 1;
    const unsigned int index = ArtistParameter::GetParameterCount();
    SYN_DEFINE_ARTIST_DROPDOWN("Quality", "", "Test", GetItem, nSelected);
    ArtistParameter* const pParameter = ArtistParameter::GetParameterByIdx(index);
    ASSERT_NE(nullptr, pParameter);
    EXPECT_EQ(ArtistParameter::APDT_DROPDOWN, pParameter->GetDataType());
    EXPECT_EQ(0, nSelected);

    const char* text = nullptr;
    EXPECT_TRUE(pParameter->GetParameterAsDropdownFncPtr()(nullptr, 1, &text));
    EXPECT_STREQ("High", text);
    EXPECT_FALSE(pParameter->GetParameterAsDropdownFncPtr()(nullptr, 2, &text));

    pParameter->GetDropdownIndex() = 1;
    EXPECT_EQ(1, nSelected);
}
