/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   Module.cpp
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

#include <algorithm>
#include <cassert>

#include <SynesthesiaCore/modules/Module.h>
#include <SynesthesiaCore/app/App.h>
using namespace SynesthesiaCore;

Module::Module(App& app, std::initializer_list<const Module*> dependencies)
    : m_rApp(app)
{
    for (const Module* const dependency : dependencies)
    {
        // A module must be declared after the modules it depends on
        assert(std::find(app.m_arrModules.begin(), app.m_arrModules.end(), dependency) != app.m_arrModules.end());
    }

    app.m_arrModules.push_back(this);
}
