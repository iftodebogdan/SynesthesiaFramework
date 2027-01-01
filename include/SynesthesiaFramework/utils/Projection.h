#pragma once

#include <glm/glm.hpp>

namespace SynesthesiaFramework
{
    // Synesthesia3D needs projection matrices that are left-handed, with y up and depths from 0 to 1, for every graphics API.
    // GLM has the others: glm::perspectiveLH_ZO() and glm::orthoLH_ZO().
    namespace Projection
    {
        // Without a far clipping plane. The angle is in radians, and the aspect ratio is the width divided by the height.
        const glm::mat4 InfinitePerspective(const float fovY, const float aspectRatio, const float zNear);
    }
}
