/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   HelloShader.cpp
 *      Author: Bogdan Iftode
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
=============================================================================*/

#include <gmtl/gmtl.h>
using namespace gmtl;

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ResourceManager.h>
#include <Synesthesia3D/VertexFormat.h>
#include <Synesthesia3D/IndexBuffer.h>
#include <Synesthesia3D/VertexBuffer.h>
using namespace Synesthesia3D;

#include <SynesthesiaCore/app/App.h>
#include <SynesthesiaCore/modules/FlyCameraModule.h>
#include <SynesthesiaCore/render/ResourceDeclarations.h>

// The shader's constants, as C++ variables
namespace HLSL
{
    #include "HelloShader.hlsl"
}

static SynesthesiaCore::Shader HelloShaderProgram("shaders/HelloShader.hlsl");

// The smallest useful application: a spinning cube, a shader and a camera to fly around with
class HelloShader : public SynesthesiaCore::App
{
protected:
    bool OnInit() override;
    void OnLoadResources() override;
    void OnUpdate(const float fDeltaTime) override;
    void OnDraw() override;
    void OnRelease() override;

private:
    SynesthesiaCore::FlyCameraModule m_tCamera { *this };

    unsigned int m_nVertexFormatIdx = ~0u;
    unsigned int m_nIndexBufferIdx = ~0u;
    unsigned int m_nVertexBufferIdx = ~0u;
    VertexBuffer* m_pCube = nullptr;

    float m_fAngle = 0.f;
};

SynesthesiaCore::App* SynesthesiaCore::CreateApp()
{
    return new HelloShader;
}

bool HelloShader::OnInit()
{
    m_tCamera.SetPosition(Vec3f(0.f, 0.f, 5.f));

    return true;
}

void HelloShader::OnLoadResources()
{
    ResourceManager* const resMan = Renderer::GetInstance()->GetResourceManager();

    m_nVertexFormatIdx = resMan->CreateVertexFormat(1, VAS_POSITION, VAT_FLOAT3, 0);
    m_nIndexBufferIdx = resMan->CreateIndexBuffer(36);
    IndexBuffer* const indexBuffer = resMan->GetIndexBuffer(m_nIndexBufferIdx);
    m_nVertexBufferIdx = resMan->CreateVertexBuffer(resMan->GetVertexFormat(m_nVertexFormatIdx), 8, indexBuffer);
    m_pCube = resMan->GetVertexBuffer(m_nVertexBufferIdx);

    const unsigned short indices[] = {
        0, 2, 1, 1, 2, 3,   // left
        4, 5, 6, 6, 5, 7,   // right
        0, 1, 4, 4, 1, 5,   // bottom
        2, 6, 3, 3, 6, 7,   // top
        0, 4, 2, 2, 4, 6,   // front
        1, 3, 5, 5, 3, 7    // back
    };
    indexBuffer->Lock(BL_WRITE_ONLY);
    indexBuffer->SetIndices(indices, 36);
    indexBuffer->Update();
    indexBuffer->Unlock();

    // Each bit of a corner's index selects its side of the cube, on one axis
    m_pCube->Lock(BL_WRITE_ONLY);
    for (unsigned int i = 0; i < 8; i++)
        m_pCube->Position<Vec3f>(i) = Vec3f(i & 4 ? 1.f : -1.f, i & 2 ? 1.f : -1.f, i & 1 ? 1.f : -1.f);
    m_pCube->Update();
    m_pCube->Unlock();
}

void HelloShader::OnUpdate(const float fDeltaTime)
{
    m_fAngle += fDeltaTime;

    const Vec2i viewportSize = GetViewportSize();
    const Matrix44f projMat = m_tCamera.GetProjectionMatrix((float)viewportSize[0] / (float)viewportSize[1]);
    const Matrix44f worldMat = makeRot(EulerAngleXYZf(m_fAngle * 0.5f, m_fAngle, 0.f), Type2Type<Matrix44f>());

    HLSL::HelloParams->WorldViewProjMat = projMat * m_tCamera.GetViewMatrix() * worldMat;
}

void HelloShader::OnDraw()
{
    Renderer* const renderer = Renderer::GetInstance();

    renderer->Clear(Vec4f(0.1f, 0.1f, 0.1f, 1.f), 1.f, 0);

    HelloShaderProgram.Enable();
    renderer->DrawVertexBuffer(m_pCube);
    HelloShaderProgram.Disable();
}

void HelloShader::OnRelease()
{
    ResourceManager* const resMan = Renderer::GetInstance()->GetResourceManager();

    if (m_nVertexBufferIdx != ~0u)
        resMan->ReleaseVertexBuffer(m_nVertexBufferIdx);
    if (m_nIndexBufferIdx != ~0u)
        resMan->ReleaseIndexBuffer(m_nIndexBufferIdx);
    if (m_nVertexFormatIdx != ~0u)
        resMan->ReleaseVertexFormat(m_nVertexFormatIdx);

    m_nVertexBufferIdx = m_nIndexBufferIdx = m_nVertexFormatIdx = ~0u;
    m_pCube = nullptr;
}
