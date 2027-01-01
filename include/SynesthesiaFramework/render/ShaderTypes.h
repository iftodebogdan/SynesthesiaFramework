#pragma once

#include <glm/glm.hpp>

namespace SynesthesiaFramework
{
    // What the GPU_* types of the shaders are in C++. Every constant starts in a register of its own, which has 4
    // floating point components.
    template<typename VECTOR>
    struct alignas(4 * sizeof(float)) ShaderVector : public VECTOR
    {
        ShaderVector() = default;
        ShaderVector(const VECTOR& value) : VECTOR(value) {}
    };

    struct alignas(4 * sizeof(float)) ShaderNumber
    {
        ShaderNumber() = default;
        template<typename NUMBER>
        ShaderNumber(const NUMBER value) : m_fValue((float)value) {}

        operator float&() { return m_fValue; }
        operator const float&() const { return m_fValue; }

    private:
        float m_fValue = 0.f;
    };
}
