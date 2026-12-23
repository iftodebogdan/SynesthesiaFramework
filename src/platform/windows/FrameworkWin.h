/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   FrameworkWin.h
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

#ifndef FRAMEWORK_WIN_H_
#define FRAMEWORK_WIN_H_

#include <SynesthesiaCore/app/Framework.h>

#define MAX_LOADSTRING 100

namespace SynesthesiaCore
{
    class FrameworkWin : public Framework
    {
    public:
        FrameworkWin() {};
        ~FrameworkWin() {};

        void Init(HINSTANCE& hInstance, int& nCmdShow);
        int Run();

        void ShowCursor(const bool bShow);
        bool IsCursorHidden();
        void SetCursorAtPos(const int x, const int y);
        void GetClientArea(int& left, int& top, int& right, int& bottom);
        void GetWindowArea(int& left, int& top, int& right, int& bottom);

        void Sleep(const unsigned int miliseconds);

        void OnSwitchToFullscreenMode();
        void OnSwitchToWindowedMode();
        void OnSwitchToBorderlessWindowedMode();

    private:
        // Windows specific stuff
        ATOM                MyRegisterClass(HINSTANCE hInstance);
        BOOL                InitInstance(HINSTANCE hInstance, int nCmdShow);
        LRESULT CALLBACK    WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
        INT_PTR CALLBACK    About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);

        HINSTANCE   m_hInstance;
        TCHAR       m_szWindowClass[MAX_LOADSTRING];
        HWND        m_hWnd;
        int         m_nCmdShow;

        void OnSetFullscreenCursor();
        void OnSetWindowedCursor();

        // Error handling
        void ErrorExit(LPTSTR lpszFunction);

        friend LRESULT CALLBACK WndProc_wrapper(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
        friend INT_PTR CALLBACK About_wrapper(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
    };
}

#endif // FRAMEWORK_WIN_H_
