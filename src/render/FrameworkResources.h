/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   FrameworkResources.h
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

#ifndef FRAMEWORK_RESOURCES_H_
#define FRAMEWORK_RESOURCES_H_

// Declares the shader constants that the framework itself owns and keeps up to date

#define APPFRAMEWORK_INTERNAL

#include <AppFramework/ResourceDeclarations.h>

namespace AppFramework
{
    namespace HLSL
    {
        #include "AppFramework/RenderTarget.hlsli"
    }
}

#endif // FRAMEWORK_RESOURCES_H_
