#include "stdafx.h"

#include <gainput/gainput.h>

#include <Synesthesia3D/Renderer.h>
using namespace Synesthesia3D;

#include <SynesthesiaCore/modules/FlyCameraModule.h>
#include <SynesthesiaCore/app/Framework.h>
#include <SynesthesiaCore/app/App.h>
#include <SynesthesiaCore/app/Time.h>
using namespace SynesthesiaCore;
using namespace gmtl;

bool CameraSettings::InfiniteProjection = true;
float CameraSettings::ZNear = 0.1f;
float CameraSettings::ZFar = 1000.f;
float CameraSettings::FoV = 60.f;
float CameraSettings::MoveSpeed = 10.f;
float CameraSettings::SpeedUpFactor = 5.f;
float CameraSettings::SlowDownFactor = 0.1f;
float CameraSettings::RotationSpeed = 75.f;

FlyCameraModule::FlyCameraModule(App& app)
    : Module(app)
    , m_fSpeedFactor(1.f)
    , m_bUserInControl(false)
    , m_pInputMap(nullptr)
{}

FlyCameraModule::~FlyCameraModule()
{
    Release();
}

bool FlyCameraModule::Init()
{
    gainput::InputManager& inputManager = *GetApp().GetInputManager();
    gainput::DeviceId mouseId = inputManager.CreateDevice<gainput::InputDeviceMouse>();
    gainput::DeviceId keyboardId = inputManager.CreateDevice<gainput::InputDeviceKeyboard>();

    m_pInputMap = new gainput::InputMap(inputManager);
    if (mouseId != gainput::InvalidDeviceId && keyboardId != gainput::InvalidDeviceId)
    {
        // Key bindings
        m_pInputMap->MapBool(CMD_CTRL_YAW, mouseId, gainput::MouseButtonLeft);
        m_pInputMap->MapBool(CMD_CTRL_PITCH, mouseId, gainput::MouseButtonLeft);
        m_pInputMap->MapBool(CMD_CTRL_ROLL, mouseId, gainput::MouseButtonRight);
        m_pInputMap->MapBool(CMD_FORWARD, keyboardId, gainput::KeyW);
        m_pInputMap->MapBool(CMD_BACKWARD, keyboardId, gainput::KeyS);
        m_pInputMap->MapBool(CMD_LEFT, keyboardId, gainput::KeyA);
        m_pInputMap->MapBool(CMD_RIGHT, keyboardId, gainput::KeyD);
        m_pInputMap->MapBool(CMD_SPEED_UP, keyboardId, gainput::KeyShiftL);
        m_pInputMap->MapBool(CMD_SLOW_DOWN, keyboardId, gainput::KeyCtrlL);
    }

    return true;
}

void FlyCameraModule::Release()
{
    delete m_pInputMap;
    m_pInputMap = nullptr;
}

void FlyCameraModule::Update(const float /*fDeltaTime*/)
{
    Framework* const pFW = Framework::GetInstance();
    if (!pFW || !m_pInputMap)
        return;

    // Handle user input
    unsigned int cmd = CMD_NONE;
    if (AcceptsInput())
    {
        // Handle user input for camera movement
        if (m_pInputMap->GetBool(CMD_FORWARD))
            cmd |= CMD_FORWARD;
        if (m_pInputMap->GetBool(CMD_BACKWARD))
            cmd |= CMD_BACKWARD;
        if (m_pInputMap->GetBool(CMD_LEFT))
            cmd |= CMD_LEFT;
        if (m_pInputMap->GetBool(CMD_RIGHT))
            cmd |= CMD_RIGHT;
        if (m_pInputMap->GetBool(CMD_SPEED_UP))
            cmd |= CMD_SPEED_UP;
        if (m_pInputMap->GetBool(CMD_SLOW_DOWN))
            cmd |= CMD_SLOW_DOWN;

        // Handle user input for camera rotation
        if (m_pInputMap->GetBool(CMD_CTRL_YAW))
            cmd |= CMD_CTRL_YAW;
        if (m_pInputMap->GetBool(CMD_CTRL_PITCH))
            cmd |= CMD_CTRL_PITCH;
        if (m_pInputMap->GetBool(CMD_CTRL_ROLL))
            cmd |= CMD_CTRL_ROLL;
    }

    const bool bRotate = (cmd & (CMD_CTRL_PITCH | CMD_CTRL_YAW | CMD_CTRL_ROLL)) != 0;
    if (bRotate != pFW->IsMouseCaptured())
        pFW->CaptureMouse(bRotate);

    int mouseX, mouseY;
    pFW->GetMouseMovement(mouseX, mouseY);
    const Vec2i viewportSize = GetApp().GetViewportSize();
    const float horizontalAngle = (float)mouseX / (float)viewportSize[0] * CameraSettings::RotationSpeed;
    const float verticalAngle = (float)mouseY / (float)viewportSize[1] * CameraSettings::RotationSpeed;

    // Update camera rotation matrix
    if (cmd & CMD_CTRL_PITCH)
        m_mRot = makeRot(EulerAngleXYZf(Math::deg2Rad(-verticalAngle), 0.f, 0.f), Type2Type<Matrix44f>()) * m_mRot;

    if (cmd & CMD_CTRL_YAW)
        m_mRot = makeRot(EulerAngleXYZf(0.f, Math::deg2Rad(-horizontalAngle), 0.f), Type2Type<Matrix44f>()) * m_mRot;

    if (cmd & CMD_CTRL_ROLL)
        m_mRot = makeRot(EulerAngleXYZf(0.f, 0.f, Math::deg2Rad(horizontalAngle)), Type2Type<Matrix44f>()) * m_mRot;

    // Update camera position vector
    if (cmd & CMD_FORWARD)
        m_vMoveVec[2] = 1.f;
    else if (cmd & CMD_BACKWARD)
        m_vMoveVec[2] = -1.f;
    else
        m_vMoveVec[2] = 0.f;

    if (cmd & CMD_LEFT)
        m_vMoveVec[0] = -1.f;
    else if (cmd & CMD_RIGHT)
        m_vMoveVec[0] = 1.f;
    else
        m_vMoveVec[0] = 0.f;

    if (cmd & CMD_SPEED_UP)
        m_fSpeedFactor = CameraSettings::SpeedUpFactor;
    else if (cmd & CMD_SLOW_DOWN)
        m_fSpeedFactor = CameraSettings::SlowDownFactor;
    else
        m_fSpeedFactor = 1.f;

    gmtl::normalize(m_vMoveVec);
    m_vMoveVec *= CameraSettings::MoveSpeed * m_fSpeedFactor * Time::GetRealDeltaTime();
    m_vPos -=
        Vec3f(m_mRot[2][0] * m_vMoveVec[2], m_mRot[2][1] * m_vMoveVec[2], m_mRot[2][2] * m_vMoveVec[2]) +
        Vec3f(m_mRot[0][0] * m_vMoveVec[0], m_mRot[0][1] * m_vMoveVec[0], m_mRot[0][2] * m_vMoveVec[0]);

    m_bUserInControl = cmd != CMD_NONE;
}

const Matrix44f FlyCameraModule::GetViewMatrix() const
{
    return m_mRot * makeTrans(m_vPos, Type2Type<Matrix44f>());
}

const Matrix44f FlyCameraModule::GetProjectionMatrix(const float aspectRatio) const
{
    Matrix44f projMat;
    const Renderer* const RenderContext = Renderer::GetInstance();

    if (CameraSettings::InfiniteProjection)
        RenderContext->CreateInfinitePerspectiveMatrix(projMat, Math::deg2Rad(CameraSettings::FoV), aspectRatio, CameraSettings::ZNear);
    else
        RenderContext->CreatePerspectiveMatrix(projMat, Math::deg2Rad(CameraSettings::FoV), aspectRatio, CameraSettings::ZNear, CameraSettings::ZFar);

    return projMat;
}
