/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   Module.h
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

#ifndef MODULE_H_
#define MODULE_H_

namespace SynesthesiaCore
{
    class App;

    // An optional feature of an application. An application adds a module by declaring it as a
    // member, after the modules it depends on. The functions below are called before their
    // counterparts in the application and in the order in which the modules were declared,
    // except for Release(), which is called after its counterpart and in reverse order.
    class Module
    {
    public:
        App& GetApp() const { return m_rApp; }

    protected:
        // Only registers the module: the application is constructed before anything is initialized
        Module(App& app);
        virtual ~Module() {}

        // Call this in the constructor for every module that this one needs. It checks that
        // the application declared them in the right order.
        void DependsOn(const Module& module) const;

        // The renderer exists, but no resources are loaded yet
        virtual bool Init() { return true; }
        // Called on a loading thread, after the render resources
        virtual void OnResourcesLoaded() {}
        virtual void Update(const float fDeltaTime) {}

        // The renderer and the render resources still exist
        virtual void Release() {}

    private:
        Module(const Module&) = delete;
        Module& operator= (const Module&) = delete;

        App& m_rApp;

        friend class App;
    };
}

#endif // MODULE_H_
