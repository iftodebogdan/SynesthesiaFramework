#include "stdafx.h"

#include <glm/gtc/matrix_transform.hpp>

#include <SynesthesiaFramework/modules/FlyCameraModule.h>
#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/app/App.h>
#include <SynesthesiaFramework/app/CommandLine.h>
#include <SynesthesiaFramework/app/Input.h>
#include <SynesthesiaFramework/app/Time.h>
#include <SynesthesiaFramework/utils/Projection.h>
using namespace SynesthesiaFramework;

bool CameraSettings::InfiniteProjection = true;
float CameraSettings::ZNear = 0.1f;
float CameraSettings::ZFar = 1000.f;
float CameraSettings::FoV = 60.f;
float CameraSettings::MoveSpeed = 10.f;
float CameraSettings::SpeedUpFactor = 5.f;
float CameraSettings::SlowDownFactor = 0.1f;
float CameraSettings::RotationSpeed = 75.f;

namespace
{
    const glm::vec3 AxisX(1.f, 0.f, 0.f);
    const glm::vec3 AxisY(0.f, 1.f, 0.f);
    const glm::vec3 AxisZ(0.f, 0.f, 1.f);

    const glm::mat4 Rotate(const float degrees, const glm::vec3& axis)
    {
        return glm::rotate(glm::identity<glm::mat4>(), glm::radians(degrees), axis);
    }
}

FlyCameraModule::FlyCameraModule(App& app)
    : Module(app)
    , m_fSpeedFactor(1.f)
    , m_bUserInControl(false)
{}

void FlyCameraModule::LookAt(const glm::vec3& target)
{
    const glm::vec3 zAxis = glm::normalize(target + m_vPos);
    const glm::vec3 up = std::abs(zAxis.y) < 0.999f ? AxisY : AxisZ;
    const glm::vec3 xAxis = glm::normalize(glm::cross(up, zAxis));
    const glm::vec3 yAxis = glm::cross(zAxis, xAxis);
    m_mRot = glm::mat4(glm::transpose(glm::mat3(xAxis, yAxis, zAxis)));
}

bool FlyCameraModule::IsPlacedByCommandLine()
{
    return CommandLine::Has("-camera-position") || CommandLine::Has("-camera-look-at") || CommandLine::Has("-camera-rotation");
}

void FlyCameraModule::ApplyCommandLine()
{
    const auto getVector = [](const char* const option)
    {
        return glm::vec3(CommandLine::GetFloat(option, 0), CommandLine::GetFloat(option, 1), CommandLine::GetFloat(option, 2));
    };

    if (CommandLine::Has("-camera-position"))
        m_vPos = -getVector("-camera-position");

    if (CommandLine::Has("-camera-look-at"))
    {
        LookAt(getVector("-camera-look-at"));
    }
    else if (CommandLine::Has("-camera-rotation"))
    {
        const glm::vec3 angles = getVector("-camera-rotation");
        m_mRot = Rotate(angles[2], AxisZ) * Rotate(angles[1], AxisX) * Rotate(-angles[0], AxisY);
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
    const glm::ivec2 viewportSize = GetApp().GetViewportSize();
    const float horizontalAngle = mouseX / (float)viewportSize[0] * CameraSettings::RotationSpeed;
    const float verticalAngle = mouseY / (float)viewportSize[1] * CameraSettings::RotationSpeed;

    // Update camera rotation matrix
    if (cmd & CMD_CTRL_PITCH)
        m_mRot = Rotate(-verticalAngle, AxisX) * m_mRot;

    if (cmd & CMD_CTRL_YAW)
        m_mRot = Rotate(-horizontalAngle, AxisY) * m_mRot;

    if (cmd & CMD_CTRL_ROLL)
        m_mRot = Rotate(horizontalAngle, AxisZ) * m_mRot;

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

    if (m_vMoveVec != glm::vec3(0.f)) // it would become NaN
        m_vMoveVec = glm::normalize(m_vMoveVec);
    m_vMoveVec *= CameraSettings::MoveSpeed * m_fSpeedFactor * Time::GetRealDeltaTime();
    m_vPos -= glm::transpose(glm::mat3(m_mRot)) * m_vMoveVec; // from view to world space

    m_bUserInControl = cmd != CMD_NONE;
}

const glm::mat4 FlyCameraModule::GetViewMatrix() const
{
    return glm::translate(m_mRot, m_vPos);
}

const glm::mat4 FlyCameraModule::GetProjectionMatrix(const float aspectRatio) const
{
    if (CameraSettings::InfiniteProjection)
        return Projection::InfinitePerspective(glm::radians(CameraSettings::FoV), aspectRatio, CameraSettings::ZNear);

    return glm::perspectiveLH_ZO(glm::radians(CameraSettings::FoV), aspectRatio, CameraSettings::ZNear, CameraSettings::ZFar);
}
