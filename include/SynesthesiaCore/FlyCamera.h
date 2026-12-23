/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   FlyCamera.h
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

#ifndef FLY_CAMERA_H_
#define FLY_CAMERA_H_

#include <gmtl/gmtl.h>

namespace gainput
{
    class InputManager;
    class InputMap;
}

namespace SynesthesiaCore
{
    struct CameraSettings
    {
        static bool InfiniteProjection;
        static float ZNear;
        static float ZFar;
        static float FoV;
        static float MoveSpeed;
        static float SpeedUpFactor;
        static float SlowDownFactor;
        static float RotationSpeed;
    };

    // A free camera: WASD to move, left mouse button to look around, right mouse button
    // to roll, left Shift to speed up and left Ctrl to slow down
    class FlyCamera
    {
    public:
        FlyCamera();
        ~FlyCamera();

        void Init(gainput::InputManager& inputManager);
        void Release();

        // Returns true if the user is controlling the camera
        const bool Update(const gmtl::Vec2i viewportSize, const bool bInputEnabled);

        // The translation part of the view matrix, i.e. the negated world space position
        const gmtl::Vec3f& GetPosition() const { return m_vPos; }
        const gmtl::Matrix44f& GetRotation() const { return m_mRot; }
        void SetPosition(const gmtl::Vec3f& pos) { m_vPos = pos; }
        void SetRotation(const gmtl::Matrix44f& rot) { m_mRot = rot; }

        const gmtl::Matrix44f GetViewMatrix() const;
        const gmtl::Matrix44f GetProjectionMatrix(const float aspectRatio) const;

    private:
        FlyCamera(const FlyCamera&) = delete;
        FlyCamera& operator= (const FlyCamera&) = delete;

        gmtl::Vec3f m_vPos;
        gmtl::Matrix44f m_mRot;
        gmtl::Vec3f m_vMoveVec;
        float m_fSpeedFactor;
        gainput::InputMap* m_pInputMap;

        enum Command
        {
            CMD_NONE        =           0,              // No input
            CMD_CTRL_YAW    =           1,              // Enable yaw control
            CMD_CTRL_PITCH  = CMD_CTRL_YAW      << 1,   // Enable pitch control
            CMD_CTRL_ROLL   = CMD_CTRL_PITCH    << 1,   // Enable roll control
            CMD_YAW_AXIS    = CMD_CTRL_ROLL     << 1,   // Analog yaw input
            CMD_PITCH_AXIS  = CMD_YAW_AXIS      << 1,   // Analog pitch input
            CMD_ROLL_AXIS   = CMD_PITCH_AXIS    << 1,   // Analog roll input
            CMD_FORWARD     = CMD_ROLL_AXIS     << 1,   // Camera move forward
            CMD_BACKWARD    = CMD_FORWARD       << 1,   // Camera move backward
            CMD_LEFT        = CMD_BACKWARD      << 1,   // Camera move left
            CMD_RIGHT       = CMD_LEFT          << 1,   // Camera move right
            CMD_SPEED_UP    = CMD_RIGHT         << 1,   // Enable faster moving camera
            CMD_SLOW_DOWN   = CMD_SPEED_UP      << 1    // Enable slower moving camera
        };
    };
}

#endif // FLY_CAMERA_H_
