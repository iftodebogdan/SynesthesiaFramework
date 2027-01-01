#pragma once

#include <random>
#include <vector>

namespace SynesthesiaFramework
{
    struct sPoint
    {
        sPoint()
            : x(0)
            , y(0)
            , m_Valid(false)
        {}
        sPoint(float X, float Y)
            : x(X)
            , y(Y)
            , m_Valid(true)
        {}
        float x;
        float y;
        bool m_Valid;
        //
        bool IsInRectangle() const
        {
            return x >= 0 && y >= 0 && x <= 1 && y <= 1;
        }
        //
        bool IsInCircle() const
        {
            float fx = x - 0.5f;
            float fy = y - 0.5f;
            return (fx*fx + fy*fy) <= 0.25f;
        }
    };

    // Can return less than NumPoints. Call it again with the same generator then
    std::vector<sPoint> GeneratePoissonPoints(std::mt19937& Generator, float MinDist, int NewPointsCount, size_t NumPoints);
}
