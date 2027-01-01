#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <Synesthesia3D/Renderer.h>
#include <Synesthesia3D/ResourceManager.h>
#include <Synesthesia3D/VertexFormat.h>
#include <Synesthesia3D/IndexBuffer.h>
#include <Synesthesia3D/VertexBuffer.h>
using namespace Synesthesia3D;

#include <SynesthesiaFramework/app/App.h>
#include <SynesthesiaFramework/modules/FlyCameraModule.h>
#include <SynesthesiaFramework/render/ResourceDeclarations.h>

// The shader's constants, as C++ variables
namespace HLSL
{
    #include "HelloShader.hlsl"
}

static SynesthesiaFramework::Shader HelloShaderProgram("shaders/HelloShader.hlsl");

// The smallest useful application: a spinning cube, a shader and a camera to fly around with
class HelloShader : public SynesthesiaFramework::App
{
public:
    HelloShader() : App({ .WindowTitle = "HelloShader" }) {}

protected:
    bool OnInit() override;
    void OnLoadResources() override;
    void OnUpdate(const float fDeltaTime) override;
    void OnDraw() override;
    void OnRelease() override;

private:
    SynesthesiaFramework::FlyCameraModule m_tCamera { *this };

    Handle<VertexFormat> m_hVertexFormat;
    Handle<IndexBuffer> m_hIndexBuffer;
    Handle<VertexBuffer> m_hVertexBuffer;
    VertexBuffer* m_pCube = nullptr;

    float m_fAngle = 0.f;
};

SynesthesiaFramework::App* SynesthesiaFramework::CreateApp()
{
    return new HelloShader;
}

bool HelloShader::OnInit()
{
    m_tCamera.SetPosition(glm::vec3(0.f, 0.f, 5.f));

    return true;
}

void HelloShader::OnLoadResources()
{
    ResourceManager* const resMan = Renderer::GetInstance()->GetResourceManager();

    m_hVertexFormat = resMan->CreateVertexFormat(1, VAS_POSITION, VAT_FLOAT3, 0);
    m_hIndexBuffer = resMan->CreateIndexBuffer(36);
    IndexBuffer* const indexBuffer = resMan->GetIndexBuffer(m_hIndexBuffer);
    m_hVertexBuffer = resMan->CreateVertexBuffer(resMan->GetVertexFormat(m_hVertexFormat), 8, indexBuffer);
    m_pCube = resMan->GetVertexBuffer(m_hVertexBuffer);

    const unsigned short indices[] = {
        0, 1, 2, 1, 3, 2,   // left
        4, 6, 5, 6, 7, 5,   // right
        0, 4, 1, 4, 5, 1,   // bottom
        2, 3, 6, 3, 7, 6,   // top
        0, 2, 4, 2, 6, 4,   // front
        1, 5, 3, 5, 7, 3    // back
    };
    indexBuffer->Lock(BL_WRITE_ONLY);
    indexBuffer->SetIndices(indices, 36);
    indexBuffer->Update();
    indexBuffer->Unlock();

    // Each bit of a corner's index selects its side of the cube, on one axis
    m_pCube->Lock(BL_WRITE_ONLY);
    for (unsigned int i = 0; i < 8; i++)
        m_pCube->Position<glm::vec3>(i) = glm::vec3(i & 4 ? 1.f : -1.f, i & 2 ? 1.f : -1.f, i & 1 ? 1.f : -1.f);
    m_pCube->Update();
    m_pCube->Unlock();
}

void HelloShader::OnUpdate(const float fDeltaTime)
{
    m_fAngle += fDeltaTime;

    const glm::mat4 projMat = m_tCamera.GetProjectionMatrix(GetAspectRatio());
    const glm::mat4 rotationX = glm::rotate(glm::identity<glm::mat4>(), m_fAngle * 0.5f, glm::vec3(1.f, 0.f, 0.f));
    const glm::mat4 worldMat = glm::rotate(rotationX, m_fAngle, glm::vec3(0.f, 1.f, 0.f));

    HLSL::HelloParams->WorldViewProjMat = projMat * m_tCamera.GetViewMatrix() * worldMat;
}

void HelloShader::OnDraw()
{
    Renderer* const renderer = Renderer::GetInstance();

    renderer->Clear(glm::vec4(0.1f, 0.1f, 0.1f, 1.f), 1.f, 0);

    HelloShaderProgram.Enable();
    renderer->DrawVertexBuffer(m_pCube);
    HelloShaderProgram.Disable();
}

void HelloShader::OnRelease()
{
    ResourceManager* const resMan = Renderer::GetInstance()->GetResourceManager();

    resMan->ReleaseVertexBuffer(m_hVertexBuffer);
    resMan->ReleaseIndexBuffer(m_hIndexBuffer);
    resMan->ReleaseVertexFormat(m_hVertexFormat);

    m_pCube = nullptr;
}
