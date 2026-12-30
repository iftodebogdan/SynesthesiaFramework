#pragma once

#include <gmtl/gmtl.h>

namespace SynesthesiaFramework
{
    // Projection matrices as Synesthesia3D needs them, for every graphics API: left-handed, with y up and depths from 0 to 1.
    // Angles are in radians, and the aspect ratio is the width divided by the height.
    namespace Projection
    {
        const gmtl::Matrix44f Perspective(const float fovY, const float aspectRatio, const float zNear, const float zFar);

        // Without a far clipping plane
        const gmtl::Matrix44f InfinitePerspective(const float fovY, const float aspectRatio, const float zNear);

        const gmtl::Matrix44f Orthographic(const float left, const float top, const float right, const float bottom, const float zNear, const float zFar);
    }
}
