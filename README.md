## Synesthesia framework [![Build status](https://github.com/iftodebogdan/SynesthesiaFramework/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/iftodebogdan/SynesthesiaFramework/actions/workflows/build.yml)
###### Application framework for the Synesthesia3D graphics layer

A static library with the parts that every application built on [Synesthesia3D](https://github.com/iftodebogdan/Synesthesia3D) needs besides its own rendering:
- Window, main loop, clock and startup, with resources loaded on all CPU cores
- Keyboard, mouse and touch input
- Fullscreen, borderless and windowed modes, resolution, refresh rate and VSync
- Render resources (models, textures, shaders, render targets) declared as global objects
- Shader constants shared between HLSL and C++: a shader's constants are C++ variables
- Render passes, organized in a tree and timed
- Artist parameters: named, categorized variables that a user interface can list and edit
- Optional modules: ImGui user interface, profiler, free camera
- Build scripts for applications, which also compile their shaders and copy them next to their data

It contains no render passes and no rendering pipeline: those belong to the application. The first one built on it is [GITechDemo](https://github.com/iftodebogdan/GITechDemo), a global illumination demo.

### Getting started
You will need Visual Studio 2026. Synesthesia3D is a git submodule, so clone the repository together with it:

```
git clone --recursive https://github.com/iftodebogdan/SynesthesiaFramework.git
```

Then double-click "setup.bat". It writes the solution of the sample with [Sharpmake](https://github.com/ubisoft/Sharpmake). It also fetches Synesthesia3D, should your clone lack it, and sets two git options that keep it in step.

The first time on a PC, this takes a few minutes, because [vcpkg](https://github.com/microsoft/vcpkg) builds the external libraries from source. You can choose where to keep the result, which all clones on the PC use.

Synesthesia3D's [README](https://github.com/iftodebogdan/Synesthesia3D#readme) lists the hardware requirements and the runtimes needed to run an application.

###### Try the sample
Open "samples\HelloShader\HelloShader.sln" and press F5, or build it from a Developer Command Prompt:

```
msbuild samples\HelloShader\HelloShader.sln -m -p:Configuration=Release
```

It shows a spinning cube. Move with W, A, S and D, hold the left mouse button to look around and the right one to roll. Left Shift speeds the camera up and left Ctrl slows it down.

After adding, moving or deleting files, run "samples\HelloShader\generate.bat" to update the projects.

###### Start your own application
Add the framework to your repository, for example as a git submodule. Then copy the sample, which is one source file, one shader and a build script. [Create a client](docs/ARCHITECTURE.md#create-a-client) lists what to change. The smallest application is:

```cpp
#include <SynesthesiaFramework/app/App.h>

class MyApp : public SynesthesiaFramework::App
{
protected:
    void OnUpdate(const float fDeltaTime) override {}
    void OnDraw() override {}
};

SynesthesiaFramework::App* SynesthesiaFramework::CreateApp()
{
    return new MyApp;
}
```

### Documentation
- [Architecture](docs/ARCHITECTURE.md): how the framework is put together and how to use and extend it
- [Known issues](docs/KNOWN_ISSUES.md)

If you've encountered any problems, be sure to [create an issue](https://github.com/iftodebogdan/SynesthesiaFramework/issues).

### License
Copyright (C) Iftode Bogdan-Marius

The framework is licensed under the [GNU General Public License, version 3](LICENSE) or later. Third party libraries, in "external" or downloaded by vcpkg, are covered by their own licenses.
