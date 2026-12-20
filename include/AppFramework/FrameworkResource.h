/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   FrameworkResource.h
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

#ifndef FRAMEWORK_RESOURCE_H_
#define FRAMEWORK_RESOURCE_H_

// The IDs of the Windows resources that the framework loads when it creates the window.
//
// Every application has its own resource script (.rc), which has to define resources
// with these IDs:
//
//   IDS_APP_TITLE    string       the title of the window
//   IDC_FRAMEWORK    string       the name of the window class
//   IDC_FRAMEWORK    menu         (not attached to the window, but part of the template)
//   IDC_FRAMEWORK    accelerators the shortcuts for IDM_ABOUT
//   IDD_ABOUTBOX     dialog       the About box
//   IDI_FRAMEWORK    icon         the large icon of the window
//   IDI_SMALL        icon         the small icon of the window
//
// To keep the IDs in one place, add this file to the resource script's read-only symbol
// directives (Visual Studio: View > Resource View > right click the .rc > Resource Includes),
// and keep only the application's own IDs in its Resource.h.

#define IDS_APP_TITLE           103
#define IDD_ABOUTBOX            103
#define IDM_ABOUT               104
#define IDM_EXIT                105
#define IDI_FRAMEWORK           107
#define IDI_SMALL               108
#define IDC_FRAMEWORK           109

#ifndef IDC_STATIC
#define IDC_STATIC              -1
#endif

#endif // FRAMEWORK_RESOURCE_H_
