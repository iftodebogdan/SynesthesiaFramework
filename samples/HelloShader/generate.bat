@echo off
rem Writes the solution for Visual Studio. Run it again after adding, moving or deleting files.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0..\..\graphics\sharpmake\generate.ps1" "%~dp0HelloShader.sharpmake.cs" %*
if errorlevel 1 (
    pause
    exit /b 1
)
