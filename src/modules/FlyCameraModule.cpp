#include "stdafx.h"

#include <SynesthesiaFramework/modules/FlyCameraModule.h>
#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/app/App.h>
#include <SynesthesiaFramework/app/CommandLine.h>
#include <SynesthesiaFramework/app/Input.h>
#include <SynesthesiaFramework/app/Time.h>
#include <SynesthesiaFramework/utils/Projection.h>
using namespace SynesthesiaFramework;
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
{}

void FlyCameraModule::LookAt(const Vec3f& target)
{
    const Vec3f zAxis = makeNormal(Vec3f(target + m_vPos));
    const Vec3f up = Math::abs(zAxis[1]) < 0.999f ? Vec3f(0.f, 1.f, 0.f) : Vec3f(0.f, 0.f, 1.f);
    const Vec3f xAxis = makeNormal(makeCross(up, zAxis));
    const Vec3f yAxis = makeCross(zAxis, xAxis);
    m_mRot.set(
        xAxis[0], xAxis[1], xAxis[2], 0.f,
        yAxis[0], yAxis[1], yAxis[2], 0.f,
        zAxis[0], zAxis[1], zAxis[2], 0.f,
        0.f, 0.f, 0.f, 1.f);
}

bool FlyCameraModule::IsPlacedByCommandLine()
{
    return CommandLine::Has("-camera-position") || CommandLine::Has("-camera-look-at") || CommandLine::Has("-camera-rotation");
}

void FlyCameraModule::ApplyCommandLine()
{
    const auto getVector = [](const char* const option)
    {
        return Vec3f(CommandLine::GetFloat(option, 0), CommandLine::GetFloat(option, 1), CommandLine::GetFloat(option, 2));
    };

    if (CommandLine::Has("-camera-position"))
        m_vPos = -getVector("-camera-position");

    if (CommandLine::Has("-camera-look-at"))
    {
        LookAt(getVector("-camera-look-at"));
    }
    else if (CommandLine::Has("-camera-rotation"))
    {
        const Vec3f angles = getVector("-camera-rotation");
        m_mRot =
            makeRot(EulerAngleXYZf(0.f, 0.f, Math::deg2Rad(angles[2])), Type2Type<Matrix44f>()) *
            makeRot(EulerAngleXYZf(Math::deg2Rad(angles[1]), 0.f, 0.f), Type2Type<Matrix44f>()) *
            makeRot(EulerAngleXYZf(0.f, Math::deg2Rad(-angles[0]), 0.f), Type2Type<Matrix44f>());
    }
}

void FlyCameraModule::Update(const float /*fDeltaTime*/)
{
    // Not earlier, because the client places the camera while it initializes
    if (!m_bCommandLineApplied)
    {
        ApplyCommandLine();
        m_bCommandLineApplied = true;
    }

    AppWindow* const pWindow = AppWindow::GetInstance();
    if (!pWindow)
        return;

    // Handle user input
    unsigned int cmd = CMD_NONE;
    if (AcceptsInput())
    {
        // Handle user input for camera movement
        if (Input::IsDown(Key::W))
            cmd |= CMD_FORWARD;
        if (Input::IsDown(Key::S))
            cmd |= CMD_BACKWARD;
        if (Input::IsDown(Key::A))
            cmd |= CMD_LEFT;
        if (Input::IsDown(Key::D))
            cmd |= CMD_RIGHT;
        if (Input::IsDown(Key::LeftShift))
            cmd |= CMD_SPEED_UP;
        if (Input::IsDown(Key::LeftCtrl))
            cmd |= CMD_SLOW_DOWN;

        // Handle user input for camera rotation
        if (Input::IsDown(MouseButton::Left))
            cmd |= CMD_CTRL_YAW | CMD_CTRL_PITCH;
        if (Input::IsDown(MouseButton::Right))
            cmd |= CMD_CTRL_ROLL;
    }

    const bool bRotate = (cmd & (CMD_CTRL_PITCH | CMD_CTRL_YAW | CMD_CTRL_ROLL)) != 0;
    if (bRotate != pWindow->IsMouseCaptured())
        pWindow->CaptureMouse(bRotate);

    float mouseX, mouseY;
    Input::GetMouseMovement(mouseX, mouseY);
    const Vec2i viewportSize = GetApp().GetViewportSize();
    const float horizontalAngle = mouseX / (float)viewportSize[0] * CameraSettings::RotationSpeed;
    const float verticalAngle = mouseY / (float)viewportSize[1] * CameraSettings::RotationSpeed;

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
    if (CameraSettings::InfiniteProjection)
        return Projection::InfinitePerspective(Math::deg2Rad(CameraSettings::FoV), aspectRatio, CameraSettings::ZNear);

    return Projection::Perspective(Math::deg2Rad(CameraSettings::FoV), aspectRatio, CameraSettings::ZNear, CameraSettings::ZFar);
}
