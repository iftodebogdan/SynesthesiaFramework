#include "stdafx.h"

#include <cmath>

#include <SynesthesiaFramework/utils/Projection.h>
using namespace gmtl;

const Matrix44f SynesthesiaFramework::Projection::Perspective(const float fovY, const float aspectRatio, const float zNear, const float zFar)
{
    const float yScale = 1.f / std::tan(fovY * 0.5f);
    const float xScale = yScale / aspectRatio;

    Matrix44f mat;
    mat.set(
        xScale, 0.f, 0.f, 0.f,
        0.f, yScale, 0.f, 0.f,
        0.f, 0.f, zFar / (zFar - zNear), -zNear * zFar / (zFar - zNear),
        0.f, 0.f, 1.f, 0.f
    );
    return mat;
}

const Matrix44f SynesthesiaFramework::Projection::InfinitePerspective(const float fovY, const float aspectRatio, const float zNear)
{
    const float yScale = 1.f / std::tan(fovY * 0.5f);
    const float xScale = yScale / aspectRatio;
    const float epsilon = 2.4e-7f; // Where nothing was drawn, the depth is 1. This makes that very far away, and not behind the camera

    Matrix44f mat;
    mat.set(
        xScale, 0.f, 0.f, 0.f,
        0.f, yScale, 0.f, 0.f,
        0.f, 0.f, epsilon + 1.f, (epsilon - 1) * zNear,
        0.f, 0.f, 1.f, 0.f
    );
    return mat;
}

const Matrix44f SynesthesiaFramework::Projection::Orthographic(const float left, const float top, const float right, const float bottom, const float zNear, const float zFar)
{
    const float xScale = 1.f / (right - left);
    const float yScale = 1.f / (top - bottom);
    const float zScale = 1.f / (zFar - zNear);

    Matrix44f mat;
    mat.set(
        2.f * xScale, 0.f, 0.f, -(left + right) * xScale,
        0.f, 2.f * yScale, 0.f, -(top + bottom) * yScale,
        0.f, 0.f, zScale, -zNear * zScale,
        0.f, 0.f, 0.f, 1.f
    );
    return mat;
}
