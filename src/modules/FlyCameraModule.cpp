/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   FlyCameraModule.cpp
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
        m_pInputMap->MapFloat(CMD_YAW_AXIS, mouseId, gainput::MouseAxisX);
        m_pInputMap->MapFloat(CMD_PITCH_AXIS, mouseId, gainput::MouseAxisY);
        m_pInputMap->MapFloat(CMD_ROLL_AXIS, mouseId, gainput::MouseAxisX);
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

    const Vec2i viewportSize = GetApp().GetViewportSize();

    // Handle user input
    unsigned int cmd = CMD_NONE;
    if (!GetApp().IsInputCaptured())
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

    // If any mouse button was just pressed, the mouse is unlikely to be in
    // the center of the screen and this might result in a "jump" in the
    // rotation of the camera. Ignore this frame's mouse movement.
    // This will introduce a one frame lag.
    Vec3f rotateDelta;
    if (m_pInputMap->GetBoolIsNew(CMD_CTRL_YAW) ||
        m_pInputMap->GetBoolIsNew(CMD_CTRL_PITCH) ||
        m_pInputMap->GetBoolIsNew(CMD_CTRL_ROLL))
    {
        rotateDelta *= 0.f;
    }
    else
    {
        // When we have an even number of pixels on one axis, the center is between
        // two adjacent pixels. Because of this, the normalized value we obtain
        // below can never be exactly 0.5f, so we apply a half-pixel offset.
        const Vec2f halfPixel(
            0.5f / (float)(viewportSize[0] - 1) * (float)(viewportSize[0] % 2 == 0),
            0.5f / (float)(viewportSize[1] - 1) * (float)(viewportSize[1] % 2 == 0)
            );
        rotateDelta.set(
            m_pInputMap->GetFloat(CMD_PITCH_AXIS),
            m_pInputMap->GetFloat(CMD_YAW_AXIS),
            m_pInputMap->GetFloat(CMD_ROLL_AXIS)
            );
        rotateDelta -= Vec3f(0.5f - halfPixel[1], 0.5f - halfPixel[0], 0.5f - halfPixel[0]);
        rotateDelta *= CameraSettings::RotationSpeed;
    }

    // Update camera rotation matrix
    if (cmd & CMD_CTRL_PITCH)
        m_mRot = makeRot(EulerAngleXYZf(Math::deg2Rad(-rotateDelta[0]), 0.f, 0.f), Type2Type<Matrix44f>()) * m_mRot;

    if (cmd & CMD_CTRL_YAW)
        m_mRot = makeRot(EulerAngleXYZf(0.f, Math::deg2Rad(-rotateDelta[1]), 0.f), Type2Type<Matrix44f>()) * m_mRot;

    if (cmd & CMD_CTRL_ROLL)
        m_mRot = makeRot(EulerAngleXYZf(0.f, 0.f, Math::deg2Rad(rotateDelta[2])), Type2Type<Matrix44f>()) * m_mRot;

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

    // Update mouse cursor
    if (cmd & (CMD_CTRL_PITCH | CMD_CTRL_YAW | CMD_CTRL_ROLL))
    {
        int wLeft, wTop, wRight, wBottom;
        pFW->GetWindowArea(wLeft, wTop, wRight, wBottom);
        const int sideBorderSize = (wRight - wLeft) - viewportSize[0];
        const int topBorderSize = (wBottom - wTop) - viewportSize[1] - sideBorderSize;
        pFW->SetCursorAtPos((wRight + wLeft - 1) / 2, (wBottom + wTop + topBorderSize - 1) / 2);
        if (!pFW->IsCursorHidden())
            pFW->ShowCursor(false);
    }
    else
    {
        if (pFW->IsCursorHidden())
            pFW->ShowCursor(true);
    }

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
