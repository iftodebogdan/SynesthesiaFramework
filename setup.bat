@echo off
rem Run this once after cloning the framework on its own.
cd /d "%~dp0"

git submodule update --init --recursive || goto error

rem Switching branches also updates Synesthesia3D, and a push stops if its commit is not on GitHub yet.
git config submodule.recurse true
git config push.recurseSubmodules check

call "%~dp0samples\HelloShader\generate.bat"
exit /b %errorlevel%

:error
pause
exit /b 1
