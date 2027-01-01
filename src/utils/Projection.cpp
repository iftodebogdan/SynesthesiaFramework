#include "stdafx.h"

#include <cmath>

#include <SynesthesiaFramework/utils/Projection.h>

const glm::mat4 SynesthesiaFramework::Projection::InfinitePerspective(const float fovY, const float aspectRatio, const float zNear)
{
    const float yScale = 1.f / std::tan(fovY * 0.5f);
    const float epsilon = 2.4e-7f; // Where nothing was drawn, the depth is 1. This makes that very far away, and not behind the camera

    glm::mat4 mat(0.f);
    mat[0][0] = yScale / aspectRatio;
    mat[1][1] = yScale;
    mat[2][2] = epsilon + 1.f;
    mat[2][3] = 1.f;
    mat[3][2] = (epsilon - 1) * zNear;
    return mat;
}
