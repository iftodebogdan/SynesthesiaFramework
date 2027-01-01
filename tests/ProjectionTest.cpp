#include "stdafx.h"

#include <SynesthesiaFramework/utils/Projection.h>
using namespace SynesthesiaFramework;

namespace
{
    const float FovY = gmtl::Math::deg2Rad(60.f);
    const float AspectRatio = 16.f / 9.f;
    const float Near = 0.5f;
    const float Far = 200.f;
    const float Tolerance = 1e-5f;

    gmtl::Vec4f Transform(const gmtl::Matrix44f& projection, const float x, const float y, const float z, const float w = 1.f)
    {
        return projection * gmtl::Vec4f(x, y, z, w);
    }

    void ExpectPosition(const gmtl::Vec4f& position, const float x, const float y, const float z)
    {
        EXPECT_NEAR(x, position[0] / position[3], Tolerance);
        EXPECT_NEAR(y, position[1] / position[3], Tolerance);
        EXPECT_NEAR(z, position[2] / position[3], Tolerance);
    }
}

TEST(ProjectionTest, PerspectiveFillsTheView)
{
    const gmtl::Matrix44f projection = Projection::Perspective(FovY, AspectRatio, Near, Far);
    for (const float z : { Near, Far })
    {
        const float top = std::tan(FovY / 2.f) * z;
        const float right = top * AspectRatio;
        const float depth = z == Near ? 0.f : 1.f;
        ExpectPosition(Transform(projection, right, top, z), 1.f, 1.f, depth);
        ExpectPosition(Transform(projection, -right, -top, z), -1.f, -1.f, depth);
    }
}

TEST(ProjectionTest, InfinitePerspectiveLooksLikePerspective)
{
    const gmtl::Matrix44f finite = Projection::Perspective(FovY, AspectRatio, Near, Far);
    const gmtl::Matrix44f infinite = Projection::InfinitePerspective(FovY, AspectRatio, Near);
    const gmtl::Vec4f expected = Transform(finite, 3.f, -2.f, 10.f);
    const gmtl::Vec4f position = Transform(infinite, 3.f, -2.f, 10.f);
    EXPECT_FLOAT_EQ(expected[0], position[0]);
    EXPECT_FLOAT_EQ(expected[1], position[1]);
    EXPECT_FLOAT_EQ(expected[3], position[3]);
}

TEST(ProjectionTest, InfinitePerspectiveHasNoFarPlane)
{
    const gmtl::Matrix44f projection = Projection::InfinitePerspective(FovY, AspectRatio, Near);
    float previous = 0.f;
    for (const float z : { Near, 1.f, 100.f, 1e4f, 1e6f })
    {
        const gmtl::Vec4f position = Transform(projection, 0.f, 0.f, z);
        EXPECT_GE(position[2] / position[3], previous) << "at " << z;
        EXPECT_LE(position[2], position[3]) << "at " << z;
        previous = position[2] / position[3];
    }
    EXPECT_NEAR(0.f, Transform(projection, 0.f, 0.f, Near)[2], Tolerance);
}

// Shaders calculate the distance from the depth, which is 1 where nothing was drawn
TEST(ProjectionTest, InfinitePerspectivePutsTheBackgroundFarAway)
{
    const gmtl::Matrix44f projection = Projection::InfinitePerspective(FovY, AspectRatio, Near);
    const float distance = projection(2, 3) / (1.f - projection(2, 2));
    EXPECT_GT(distance, 1e6f);
    EXPECT_TRUE(std::isfinite(distance));
}

TEST(ProjectionTest, OrthographicFillsTheView)
{
    const gmtl::Matrix44f projection = Projection::Orthographic(-10.f, 40.f, 30.f, 20.f, 5.f, 25.f);
    ExpectPosition(Transform(projection, -10.f, 40.f, 5.f), -1.f, 1.f, 0.f);
    ExpectPosition(Transform(projection, 30.f, 20.f, 25.f), 1.f, -1.f, 1.f);
    ExpectPosition(Transform(projection, 10.f, 30.f, 15.f), 0.f, 0.f, 0.5f);
}
