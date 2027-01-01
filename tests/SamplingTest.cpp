#include "stdafx.h"

#include <SynesthesiaFramework/utils/GaussianFilter.h>
#include <SynesthesiaFramework/utils/PerlinNoise.h>
#include <SynesthesiaFramework/utils/Poisson.h>
using namespace SynesthesiaFramework;

namespace
{
    bool AreEqual(const std::vector<sPoint>& a, const std::vector<sPoint>& b)
    {
        return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const sPoint& p, const sPoint& q) { return p.x == q.x && p.y == q.y; });
    }
}

TEST(PoissonTest, PointsAreInTheCircleAndApart)
{
    const size_t count = 64;
    const float distance = 0.1f;
    for (unsigned int seed = 0; seed < 100; seed++)
    {
        SCOPED_TRACE("seed " + std::to_string(seed));
        std::mt19937 generator(seed);
        const std::vector<sPoint> points = GeneratePoissonPoints(generator, distance, 30, count);
        EXPECT_FALSE(points.empty());
        for (size_t i = 0; i < points.size(); i++)
        {
            EXPECT_TRUE(points[i].IsInCircle()) << "point " << i << " at " << points[i].x << ", " << points[i].y;
            for (size_t j = 0; j < i; j++)
                EXPECT_GE(std::hypot(points[i].x - points[j].x, points[i].y - points[j].y), distance * 0.9999f);
        }
    }
}

TEST(PoissonTest, OnlyDependsOnTheGenerator)
{
    std::mt19937 first(7), second(7);
    const std::vector<sPoint> points = GeneratePoissonPoints(first, 0.1f, 30, 32);
    EXPECT_TRUE(AreEqual(points, GeneratePoissonPoints(second, 0.1f, 30, 32)));
    EXPECT_FALSE(AreEqual(points, GeneratePoissonPoints(first, 0.1f, 30, 32))) << "a second pattern has to be another one";
}

TEST(PerlinTest, OnlyDependsOnTheSeed)
{
    Perlin first(4, 0.05, 1.0, 42), second(4, 0.05, 1.0, 42), other(4, 0.05, 1.0, 43);
    bool bDiffers = false;
    for (int i = 0; i < 1000; i++)
    {
        const float x = i * 0.73f, y = i * 0.31f;
        const float value = first.Get(x, y);
        rand();
        EXPECT_EQ(value, second.Get(x, y));
        bDiffers |= value != other.Get(x, y);
    }
    EXPECT_TRUE(bDiffers);
}

TEST(PerlinTest, IsSmoothAndVaries)
{
    Perlin noise(1, 0.05, 1.0, 42);
    float lowest = 1.f, highest = -1.f;
    for (int i = 0; i < 20000; i++)
    {
        const float x = i * 0.1f;
        const float value = noise.Get(x, 3.7f);
        EXPECT_NEAR(value, noise.Get(x + 0.1f, 3.7f), 0.03f) << "at " << x;
        lowest = std::min(lowest, value);
        highest = std::max(highest, value);
    }
    EXPECT_GE(lowest, -1.f);
    EXPECT_LE(highest, 1.f);
    EXPECT_LT(lowest, -0.2f);
    EXPECT_GT(highest, 0.2f);
}

TEST(GaussianFilterTest, WeightsAreSymmetricAndAddUpToOne)
{
    for (const unsigned int size : { 1u, 4u, 7u, 15u })
    {
        SCOPED_TRACE("size " + std::to_string(size));
        std::vector<float> weights(size);
        CreateGaussianFilter(weights.data(), size, 2.f);

        float sum = 0.f;
        for (unsigned int i = 0; i < size; i++)
        {
            sum += weights[i];
            EXPECT_FLOAT_EQ(weights[i], weights[size - 1 - i]);
            if (i > 0 && i < (size + 1) / 2)
                EXPECT_GT(weights[i], weights[i - 1]);
        }
        EXPECT_NEAR(1.f, sum, 1e-5f);
    }
}
