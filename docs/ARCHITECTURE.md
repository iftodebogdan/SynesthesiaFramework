# Synesthesia framework architecture

The framework's structure, contracts and pitfalls, so that a change can start here and not with a read of every source file.

## Contents

1. [How to read and maintain this document](#1-how-to-read-and-maintain-this-document)
2. [Overview](#2-overview)
3. [Layout](#3-layout)
4. [Application and lifecycle](#4-application-and-lifecycle)
5. [Modules](#5-modules)
6. [External libraries](#6-external-libraries)
7. [Render resources](#7-render-resources)
8. [Shaders and their constants](#8-shaders-and-their-constants)
9. [Render passes](#9-render-passes)
10. [Artist parameters](#10-artist-parameters)
11. [Build](#11-build)
12. [How to make common changes](#12-how-to-make-common-changes)
13. [Portability and known issues](#13-portability-and-known-issues)

## 1. How to read and maintain this document

- Read sections 2 to 4, then only the sections your task touches. Open sources for the details of what you are changing.
- **The code is the authority.** Where this document disagrees with it, fix the document in the same change.
- **Update it in the same change** when files, structure, public headers, build rules or behaviour change. Known defects belong in [KNOWN_ISSUES.md](KNOWN_ISSUES.md), not here.
- Cite files and symbol names, never line numbers.
- State only what the code shows. Label anything unverified.

## 2. Overview

The framework sits between the graphics layer and an application (the "client"):

```text
client        its App class, render passes, pipeline, shaders, user interface content
framework     window, main loop, loading, display modes, render resources, passes, modules
Synesthesia3D thin graphics layer over Direct3D 12, Direct3D 11, Vulkan and Direct3D 9
```

- It is one **static library**, `SynesthesiaFramework`, with its public headers in `include/SynesthesiaFramework/` and everything in the namespace `SynesthesiaFramework`.
- It holds only what is not a render pass or a pipeline. Each client writes those itself.
- Nothing in it knows about a particular client. Its include paths contain no client folder, so a wrong dependency does not compile.
- Optional features are **modules**: the client gets one by declaring it as a member of its app. There is no base class per feature.

A complete client is [samples/HelloShader](../samples/HelloShader/src/HelloShader.cpp).

## 3. Layout

```text
include/SynesthesiaFramework/app/      App, AppWindow, CommandLine, Input, Time
include/SynesthesiaFramework/modules/  Module and the modules
include/SynesthesiaFramework/render/   render resources, render passes, artist parameters
include/SynesthesiaFramework/utils/    the infinite projection matrix, Perlin noise, Poisson points, Gaussian filter, a list with a lock
src/                                   the implementations, in matching folders, and the precompiled header
src/platform/sdl/                      entry point, window, input, cursor: everything that uses SDL3
src/platform/windows/                  what SDL3 does not have (message loop, loading console, build time), default icon
shaders/SynesthesiaFramework/          Common.hlsli (for every shader), ImGui.hlsl
graphics/                              Synesthesia3D (git submodule)
external/                              imgui, and the vcpkg recipe for FLIP
tests/                                 the test program
tools/                                 for the render test: ImageComparer, and the script
samples/HelloShader/                   the smallest client, with its own solution
sharpmake/                             build scripts, included by clients
docs/                                  this document and the known issues
vcpkg.json                             external libraries that vcpkg builds: FLIP and SDL3
setup.bat                              once, after cloning the framework on its own: submodule and git options, then the sample's generate.bat
.github/workflows/                     builds the sample for every pull request on GitHub, runs the tests, starts the sample in software rendering mode, and merges the pull request
```

Headers are included with their full path: `<SynesthesiaFramework/app/App.h>`.

| Header | Declares |
|---|---|
| `app/App.h` | `App`, `StartupSettings`, `WindowSettings`, `CreateApp()` |
| `app/AppWindow.h` | `AppWindow`: runs the application, and is its interface to the platform (window, cursor, mouse capture, text input, pausing, quitting) |
| `app/CommandLine.h` | `CommandLine`: the options that the application was started with |
| `app/Input.h` | `Input`: the keyboard and the mouse, with `Key` and `MouseButton` |
| `app/Time.h` | `Time`: the application's clock |
| `modules/Module.h` | `Module` |
| `modules/ImGuiModule.h`, `ProfilerModule.h`, `FlyCameraModule.h` | the modules, and `CameraSettings` |
| `render/RenderResource.h` | `RenderResource`, `Model`, `Texture`, `Shader`, `RenderTarget`, `ShaderConstantTemplate` |
| `render/ResourceDeclarations.h` | macros for declaring resources; also what a shader needs to be included from C++ |
| `render/ResourceDefinitions.h` | macros for creating resources |
| `render/RenderPass.h` | `RenderPass`, `IMPLEMENT_RENDER_PASS` |
| `render/ArtistParameter.h` | `ArtistParameter`, and the macros for creating one |

The names `Model`, `Texture` and `RenderTarget` exist both here and in Synesthesia3D. The framework's classes wrap those, so a file that opens both namespaces has to qualify them.

## 4. Application and lifecycle

### The client's side

A client derives from `App` and defines `CreateApp()`:

```cpp
SynesthesiaFramework::App* SynesthesiaFramework::CreateApp()
{
    return new MyApp;
}
```

The entry point (`main()` in `src/platform/sdl/main.cpp`) is in the library. A client that forgets `CreateApp()` gets an unresolved external that names it. This works because the framework is a static library. As a DLL, it could not call back into the client by name: the client would have to own the entry point and pass the function in.

| Override | Called |
|---|---|
| `OnInit()` | once, on the main thread. The renderer exists, but no resources are loaded. Returning `false` ends the application with an error |
| `OnLoadResources()` | once, **on a loading thread** |
| `OnUpdate(fDeltaTime)` | every frame. Required |
| `OnDraw()` | every frame, between the renderer's `BeginFrame()` and `EndFrame()`. Skipped while the device is lost. Required |
| `OnRelease()` | once, at exit. The renderer and the resources still exist |

`Init()`, `Release()`, `LoadResources()`, `Update()` and `Draw()` are called by the framework, not by the client.

### Startup

`AppWindow::Run()` drives everything. `AppWindow` is one class, but its functions are spread over three files: `src/app/AppWindow.cpp` has what does not depend on the platform, `src/platform/sdl/AppWindowSDL.cpp` what SDL provides, and `src/platform/windows/AppWindowWin.cpp` the rest.

1. Calls `CreateApp()`. The app's constructor runs here, after every global object exists. It passes its `StartupSettings` to `App`. Modules register themselves; nothing is initialized yet.
2. Creates the window (hidden) and, if `StartupSettings::ShowConsole` is set, the console that shows the loading log.
3. `App::InitRenderer()` creates the renderer, on the first of Direct3D 12, 11 and 9 that works, unless the [command line](#command-line-options) names an API. `App::Init()` calls `Init()` on every module, then `OnInit()`, then builds the lists of supported resolutions and refresh rates and picks the highest of each.
4. Starts one loading thread per logical processor. Each runs `App::LoadResources()`: it takes the next resource that nobody has started and initializes it, until none are left.
5. The first thread to run out of resources calls `OnResourcesLoaded()` on every module, then `OnLoadResources()`.
6. When all threads have ended, the framework checks that every file could be loaded. Then Profile and Release builds close the console, and the window is shown, maximized.

If the window, the renderer or the app cannot be initialized, the framework shows an error and exits with a code other than zero, without calling `Release()`. If a model or texture cannot be loaded, it also shows an error and returns such a code, but goes through the normal exit.

**At step 5, the other threads may still be busy with their last resource.** Code in `OnResourcesLoaded()` or `OnLoadResources()` that reads a resource has to call its `WaitUntilInitialized()` first, and leave it alone if that returns `false`: the framework only reports missing files after this step.

### Frame

1. `AppWindow::ProcessMessages()` handles SDL's events and passes the user's input to `Input`. It stops after a key or a mouse button is pressed, and the rest waits for the next frame, so that a press shorter than a frame is not missed. The loop over Windows' messages is our own (`PumpWindowMessages()`), because a fast mouse can keep SDL's loop busy for longer than a frame. It passes the messages of a finger directly to `OnTouch()`, which sends the events that SDL would send. Windows would turn them into mouse messages, which takes several milliseconds per tap and holds back the press until the finger is lifted.
2. `AppWindow::UpdateApp()`: advances `Time`, then `App::Update()`:
   - reads the size of the window (`GetViewportSize()`, `GetAspectRatio()`);
   - applies changes in `WindowSettings` or the window's size (`HasDisplayModeChanged()` tells the rest of the frame);
   - updates the modules, then calls `OnUpdate()`.
3. `App::Draw()`: presents the **previous** frame, then `BeginFrame()`, `OnDraw()`, `EndFrame()`. Presenting late gives the GPU more time.

In Release builds, drawing stops while the window is not in focus; updates continue. Exclusive fullscreen mode is an exception: `App::Draw()` is still called there, because Direct3D 12 only leaves that mode during a call to the renderer, which then draws nothing. Debug and Profile builds keep drawing. Losing the focus also releases every key and button in `Input`, and ends the capture of the mouse.

### Shutdown

`App::Release()` undoes startup in the opposite order: `OnRelease()`, the modules from last to first, all render resources, the renderer. Then the app is deleted.

### Command line options

| Option | Effect |
|---|---|
| `-api <name>` | only uses this graphics API: `d3d12`, `d3d11`, `vulkan`, `d3d9`, `d3d9on12`, or `null`, which draws nothing. If it does not work, the application ends with an error |
| `-software-renderer` | draws on the processor instead of the graphics card. Slow, but the picture does not depend on the card or its driver. Direct3D 12 and 11 use WARP, which is part of Windows. Vulkan needs a driver for it, such as [Mesa](https://www.mesa3d.org)'s lavapipe: if it is not installed, set the environment variable `VK_DRIVER_FILES` to the path of its `lvp_icd.x86_64.json`, with backslashes. Not on Direct3D 9 and 9On12 |
| `-screenshot <file> <frame>` | saves this frame as PNG, counted from 1 after loading, and exits. The exit code is not zero if that fails |
| `-unattended` | for scripts, when nobody is there to use the application: the window stays hidden and has 960 x 540 pixels, without fullscreen or borderless mode or VSync. Errors and failed asserts go to stderr instead of a dialog, and the loading log to stdout instead of a console |
| `-deterministic` | two runs draw the same: `Time` advances by 1/60 of a second per frame |
| `-camera-position <x> <y> <z>` | where `FlyCameraModule` starts, instead of where the client places it |
| `-camera-look-at <x> <y> <z>` | the point that it looks at |
| `-camera-rotation <yaw> <pitch> <roll>` | the same as angles in degrees: to the right from the Z axis, up, and clockwise. Ignored together with `-camera-look-at` |
| `-renderdoc` | loads [RenderDoc](https://renderdoc.org), if it is installed, so that it can attach to the application at any time ("File", "Attach to Running Instance"). RenderDoc does not support Direct3D 9 |
| `-pix` | the same for [PIX](https://devblogs.microsoft.com/pix/) (tab "Attach", with "For GPU Capture"), which only supports Direct3D 12 |
| `-gpuvalidation` | turns on GPU-based validation in Debug builds, on Direct3D 12, Vulkan and Direct3D 9On12. It finds mistakes that the debug layers miss, but the first picture can take half a minute |

The client can have options of its own, with `CommandLine::Has("-option")`, `CommandLine::GetValue("-option")` and `CommandLine::GetFloat("-option")`.

A [render test](#render-test) combines them, for example `-unattended -deterministic -software-renderer -screenshot image.png 30`. The client has to do its part for `-deterministic`: use `Time` for everything that moves and fixed seeds for random numbers, and leave out the rest if `CommandLine::IsDeterministic()`. `IsUnattended()` and `IsTakingScreenshot()` tell about the other two.

### Settings and state

- `StartupSettings` is what the app passes to the constructor of `App`, and it cannot be changed later: the title of the window, and whether to show the loading console, keep the display awake, and add the configuration and build time to the title. The title is empty and these are off by default. `D3D9HalfPixelCorrection` is on by default: Direct3D 9 then draws the same picture as the other graphics APIs, although the centers of its pixels are elsewhere (`RendererSettings::bD3D9HalfPixelCorrection` of Synesthesia3D). `App::GetStartupSettings()` returns them.
- `WindowSettings` holds static variables (fullscreen, borderless, resolution, refresh rate, VSync). Change one at any time; the next update applies it. A client can expose them as artist parameters, with `App::GetSupportedResolutionList()` and `GetSupportedRefreshRateList()` filling the dropdowns. A change made while the device is lost is applied when it is back. The lists are then built again, because the display may be another one, for example after a Remote Desktop session is connected from another PC. If the display refuses a fullscreen mode, the app switches to borderless instead.
- `Time::GetDeltaTime()` is zero while updates are paused (`AppWindow::PauseUpdate()`). `GetRealDeltaTime()` never pauses: use it for the user interface and the camera. Both are zero, or close to it, on the first frame, so do not divide by them.
- `Input` holds the state of the keyboard and the mouse for this frame. Letters, digits and symbols follow the keyboard layout. `GetText()` returns what was typed, but only after `AppWindow::EnableTextInput()`; `ImGuiModule` calls that whenever a text field is active.
- `AppWindow::GetInstance()->Quit()` ends the application.

## 5. Modules

A module is an optional feature with its own setup, update and cleanup. The client declares it as a member of its app:

```cpp
class MyApp : public SynesthesiaFramework::App
{
    ...
    SynesthesiaFramework::ImGuiModule     m_tImGui    { *this };
    SynesthesiaFramework::ProfilerModule  m_tProfiler { *this, m_tImGui };
    SynesthesiaFramework::FlyCameraModule m_tCamera   { *this };
};
```

- The constructor of `Module` registers it with the app. It must do nothing else: the renderer does not exist yet. Real setup belongs in `Init()`.
- `Init()`, `OnResourcesLoaded()` and `Update()` run in declaration order, before the client's counterpart. `Release()` runs in reverse order, after the client's.
- A module that needs another takes it as a constructor parameter and calls `DependsOn()` with it. An assert there checks that the other one was declared first. The compiler does not catch a wrong order.
- `Update()` is for what always has to happen. **What the client may want to control, it calls itself**: drawing the user interface, building the profiler's windows.

| Module | Provides | The client |
|---|---|---|
| `ImGuiModule` | sets up ImGui, feeds it input, draws its output. `HasFocus()` tells whether the user interface is using the input | wraps its ImGui code in `BeginUI()` and `EndUI()`, then calls `DrawUI()` with a render target or the back buffer active |
| `ProfilerModule` | windows with the CPU and GPU time of every render pass | calls `SetRootPass()` in `OnInit()`, and `BuildUI()` between `BeginUI()` and `EndUI()` |
| `FlyCameraModule` | a free camera with keyboard and mouse control | reads `GetViewMatrix()` and `GetProjectionMatrix()`; `CameraSettings` has the speeds, planes and field of view |

Notes:

- **The client decides who gets the user's input.** `FlyCameraModule` always listens to it and does not know about the user interface. An app that has both derives its own camera module, takes the `ImGuiModule` as a dependency and overrides `AcceptsInput()` to return `!HasFocus()`. GITechDemo does this.
- Pass textures to ImGui as `ImGuiModule::GetTextureID(handle)`. An image whose texture is released before it is drawn is skipped.
- `ImGuiModule::SetTextureView()` selects the mip level, cube face and depth slice for every image in the frame, and whether to ignore the alpha channel.
- The profiler needs profile markers, so it shows nothing in Release builds. Pass names must be unique within their parent, because passes are told apart by a hash; `SetRootPass()` checks this in Debug builds.
- `FlyCameraModule` captures the mouse (`AppWindow::CaptureMouse()`) while the user looks around. SDL then hides the cursor and reports movements that the pointer speed and acceleration set in Windows do not affect. `CaptureMouse()` handles two peculiarities: SDL would leave the cursor where the movement took it, and over Remote Desktop its first movement can be a jump. For a finger, SDL is not involved in the capture: there is no cursor to hold in place, and starting and ending it takes several milliseconds.
- The [options for the camera](#command-line-options) take effect at the first `Update()`, after the client has placed the camera. A client that moves the camera by itself should not do it if `IsPlacedByCommandLine()`.
- `FlyCameraModule::GetPosition()` is the translation of the view matrix, which is the **negated** world position.

All modules are in the one library. The linker takes only the object files that an application needs, so an app without `ImGuiModule` contains no ImGui code.

## 6. External libraries

Each library has **one owner that sets it up**. A wrapper is worth it when it makes a library easier to replace or to use, but not when it would only repeat the library's functions, because then every feature has to be added a second time.

| Library | Owner | Used through |
|---|---|---|
| Synesthesia3D | `App` | `Renderer::GetInstance()` |
| SDL3 (window, input) | `AppWindow` | `AppWindow` and `Input` |
| ImGui 1.52 | `ImGuiModule` | `ImGui::` functions |
| [FLIP](https://github.com/NVlabs/flip) (difference between images) | `ImageComparer` | only there |

**SDL3 is wrapped**: only `src/platform/sdl/` uses it, so that it can be replaced there without touching anything else. Its include path only reaches the framework's own project. When a client needs something from SDL, add it to `AppWindow` or `Input`.

SDL3 and FLIP come from vcpkg, SDL3 in the version that `vcpkg.json` names. vcpkg does not have FLIP, so its recipe is in `external/vcpkg-ports/flip`, pinned to a commit. [Synesthesia3D's document](https://github.com/iftodebogdan/Synesthesia3D/blob/main/docs/ARCHITECTURE.md#external-libraries) explains how this works, and how to update a library. In Debug builds, you can step through SDL's code with the debugger.

A library that the framework itself needs belongs to `App`. An optional one belongs to a module.

## 7. Render resources

A render resource is a **global object** that describes what to load. The framework initializes all of them at startup and frees them at exit.

```cpp
// In a header, for everyone who uses them
SYN_DECLARE_SHADER(BloomShader);
SYN_DECLARE_RENDER_TARGET(BloomBuffer);

// In exactly one source file, which includes ResourceDefinitions.h
SYN_DEFINE_SHADER(BloomShader, "shaders/Bloom.hlsl");
SYN_DEFINE_DYNAMIC_RENDER_TARGET(BloomBuffer, PF_A16B16G16R16F, 0.25f, 0.25f, PF_NONE);
```

- Paths are relative to the working directory, which is the run folder (section 11).
- `Model` also loads the textures its materials refer to and owns them, even if another model uses the same files. What a texture slot is used for is up to the client. `Shader` holds a vertex and a pixel shader from the same file.
- A **dynamic** render target is sized as a fraction of the back buffer and follows its size. A **static** one has a fixed size.
- Loading starts in the order in which the objects were created. Declaring the slowest first shortens loading.
- Constructors add the object to a list, destructors remove it. The list is a function-local static, so it works whatever order globals are constructed in.
- `Init()` returns `false` if another thread has already started the resource, or if loading failed. `HasFailed()` tells which. `Free()` undoes a successful `Init()`, after which the resource can be initialized again.

**Rules:**

- `RenderTarget::Enable()` and `Disable()` nest like Synesthesia3D's: disable only the active one.
- `RenderResource::GetResourceList()` is a `ThreadSafeList`: a `Reader` or `Writer` keeps it locked for as long as it exists. Meanwhile, don't create or delete a resource, and don't call `GetResourceCountByType()`: they lock the list too.
- A client can add a resource type: derive from `RenderResource`, use a type value starting at `RES_CLIENT_BEGIN` and override `GetResourceTypeName()`, `Init()` and `Free()`. `Init()` must call `RenderResource::Init()` first and stop if that returns `false`, and set `bIsInitialized` at the end. If loading fails, it must set `bHasFailed` instead and return `false`: other threads may be waiting for one of the two.

## 8. Shaders and their constants

One `.hlsl` file holds a vertex shader (`vsmain`), a pixel shader (`psmain`) and their constants. **The same file is also included from C++**, where the constants become variables:

```hlsl
#include "SynesthesiaFramework/Common.hlsli"

TEXTURE_2D_RESOURCE(Bloom_Source);
CBUFFER_RESOURCE(Bloom,
    GPU_float4 TexSize;
    GPU_float Power;
);

#ifdef HLSL
// structures, vsmain and psmain
#endif
```

```cpp
#include <SynesthesiaFramework/render/ResourceDeclarations.h>
namespace HLSL
{
    #include "Bloom.hlsl"
}

HLSL::BloomParams->Power = 2.f;
HLSL::Bloom_Source = BloomBuffer.GetRenderTarget()->GetColorBuffer(0);

BloomShader.Enable();       // uploads the current values
// draw
BloomShader.Disable();
```

- `CBUFFER_RESOURCE(Name, ...)` creates `NameParams`. In C++ it is used with `->`.
- Everything outside `#ifdef HLSL` must compile as both HLSL and C++. Constants use the `GPU_*` types, which give both sides the same memory layout: a register of 4 components for every number, vector and matrix column. In C++ they are [GLM](https://github.com/g-truc/glm)'s matrices, and for numbers and vectors the types in `ShaderTypes.h`, which can be used like a `float` or a `glm::vec3`.
- **A constant is matched to shaders by its name alone**, and every shader that declares the name gets the same value. Never declare one name twice with different types or meanings.
- Any number of source files can include the same shader; they share one object per constant.
- A value changed after `Enable()` is not uploaded until `CommitShaderInputs()`.
- In shaders, `VERTEX` or `PIXEL` tells which of the two is being compiled, and `D3D9`, `D3D11`, `D3D12` or `VULKAN` for which graphics API. `NVRHI` is defined as well for every backend that is built on [NVRHI](https://github.com/NVIDIA-RTX/NVRHI), which are the last three. `D3D9_HALF_PIXEL_CORRECTION` is defined on Direct3D 9, unless the application has turned `StartupSettings::D3D9HalfPixelCorrection` off. Shaders of the framework have to work with and without it.
- Read a texture with `SampleTexture(Bloom_Source, coord)`, or with `SampleTextureLevel(Bloom_Source, coord, mip)` to choose the mip level, or `SampleTextureLevel0(Bloom_Source, coord)` for the first one. `tex2D()` and `Sample()` do not work with every graphics API. As a parameter of a function, a texture has the type `Sampler1D`, `Sampler2D`, `Sampler3D` or `SamplerCube`.

Shaders are compiled at **run time**, from the files in the run folder. The build compiles them too, only to report errors early.

## 9. Render passes

`RenderPass` is a node in a tree: the constructor takes the pass's name and its parent. The client creates the root and draws it from `OnDraw()`.

```cpp
class BloomPass : public SynesthesiaFramework::RenderPass
{
    IMPLEMENT_RENDER_PASS(BloomPass)
};
```

The macro declares the constructor, the destructor and the four functions below. The class has to define them all.

| Function | Called |
|---|---|
| `Update(fDeltaTime)` | right before `Draw()`, during drawing |
| `Draw()` | every frame, in the order in which passes were created |
| `AllocateResources()` | when the client calls it on the root, normally from `OnLoadResources()` (section 4 has the rule about waiting for resources) |
| `ReleaseResources()` | when the client calls it on the root, normally from `OnRelease()` |

- A pass with children draws them by calling `DrawSubpasses()` in its own `Draw()`. Leaving that call out skips the whole branch.
- The parent already visits every level of children for `AllocateResources()` and `ReleaseResources()`. **An override must not call the base version**, or its children are visited twice.
- Update and draw are timed and marked for graphics debuggers. The timers exist only in Debug and Profile builds.

## 10. Artist parameters

An `ArtistParameter` gives a variable a name, a description, a category, a step size and a default value, so that a user interface can list and edit it. The framework keeps the list (`GetParameterCount()`, `GetParameterByIdx()`); displaying it is up to the client.

- Create them with `SYN_DEFINE_ARTIST_PARAMETER`, `SYN_DEFINE_ARTIST_BOOLPARAM` and `SYN_DEFINE_ARTIST_DROPDOWN`.
- The variable can be a `float`, `int`, `bool` or a shader's `GPU_float`.
- **The constructor writes the default value into the variable.** A default given anywhere else is overwritten.

## 11. Build

The projects are generated by [Sharpmake](https://github.com/ubisoft/Sharpmake), as explained in [Synesthesia3D's document](https://github.com/iftodebogdan/Synesthesia3D/blob/main/docs/ARCHITECTURE.md#4-build): a `generate.bat` writes the solution for Visual Studio 2026, and has to run again after files were added, moved or deleted. C++20, 64-bit Windows, with the configurations Debug, Profile and Release.

`sharpmake/SynesthesiaFramework.sharpmake.cs` describes:

| Class | Role |
|---|---|
| `SynesthesiaFramework` | the library |
| `ImGui`, `FrameworkLibraries` | its external libraries, all static. ImGui is a project of the solution, the others come from vcpkg |
| `ImageComparer` | the program that compares a rendered image with a reference, always built in Release. A client that has a [render test](#render-test) adds a dependency on it |
| `Application` | base class for the project of a client: `src` and `shaders` folders next to its script, a dependency on the library, Synesthesia3D's linker option for programs, the shader rules below, and the run folder as the debugger's working directory |

A client builds everything, the framework included, into its own `build` folder:

| Output | Path |
|---|---|
| binaries | `build/bin/<configuration>/` |
| run folder (working directory) | `build/run/` |
| tools | `build/tools/` |
| compiled shader listings | `build/obj/shaders/` |
| libraries from vcpkg | `build/libraries/` |

### Shader rules

Each shader in the client's and the framework's `shaders` folders gets a build step:

- An `.hlsl` file is compiled as a vertex and as a pixel shader, for Direct3D 9, 11 and 12 and for Vulkan. `ShaderBuildStep` in Synesthesia3D's script has the compilers and their options. An error fails the build. Then the file is copied to `build/run/shaders/`, where the application compiles it again at run time.
- An `.hlsli` file is only copied. Changing one compiles all shaders again.

Visual Studio's shader editor (HLSL Tools) ignores the project. It finds includes through the `shadertoolsconfig.json` in the client's `shaders` folder.

### Tests

`SynesthesiaFrameworkTests` is part of the solution of HelloShader, and uses Google Test. `sharpmake/SynesthesiaFrameworkTests.sharpmake.cs` describes it; clients do not include that script. GitHub runs it in every configuration.

- It covers the camera, the projection matrices, the memory layout of the `GPU_*` types, the command line, the clock, the sampling patterns and noise, the order in which modules are called, and the artist parameters. Nothing covers input and fullscreen mode.
- `RunApp()` in `tests/TestApp.h` runs a complete application, from `CreateApp()` to the exit code, with the options `-unattended -api null`: its window stays hidden, and it needs no graphics card.

### Render test

`tools/render_test.ps1` tells whether a client still renders what it has to. It needs the client's program, the folder of the reference images, and the client's own options, for example for the camera. [GITechDemo](https://github.com/iftodebogdan/GITechDemo/blob/main/tests/render_test.bat) has an example. Every image is rendered with `-unattended -deterministic -screenshot`.

In software rendering mode, always:

| Rendered by | Compared with | Limit |
|---|---|---|
| Direct3D 12 and 11 | the reference of Direct3D 12 with WARP | 0.02 |
| Vulkan | the reference of Vulkan with lavapipe | 0.02 |
| Vulkan | the reference of Direct3D 12 with WARP | 0.05 |

On the graphics card, if the PC has one:

| Rendered by | Compared with | Limit |
|---|---|---|
| Direct3D 11, Vulkan, Direct3D 9 and 9On12 | what Direct3D 12 has just rendered on the same card | 0.02 |
| Direct3D 12 | the local reference: what this card rendered before. It is in the subfolder `local` of the references, which git has to ignore, and has the version of the driver in its name. The first run creates it. It stays after an update of the driver, and the result then tells both versions | 0.02 |

- `ImageComparer` measures the difference with FLIP, which estimates how much a person notices when switching between two images. It takes the average of each block of 32 x 32 pixels, and the block that differs most counts: 0 is the same, 1 is black instead of white. So a small mistake does not get lost in the rest of the image.
- WARP and lavapipe are downloaded in pinned versions into `build/tools/`, because other versions render slightly different images. Their version is in the name of the reference. After an update of one, the test asks for a new reference.
- The rendered images, the logs and, for an image that differs, a map of the differences are in `build/render_test/`. If something differs, `render_test.png` there shows every reference, rendered image and map side by side. The differences in a map are multiplied so that small ones are visible too, and the text above it tells by how much, for example "Differences (6x)".
- On GitHub, the results also go to the summary page of the run.
- With `-Update`, the new images replace the references, including the local one.

### Things to know

- `_DEBUG` and `_PROFILE` decide whether Synesthesia3D's profile markers, and the framework's timers, exist. Every project gets them from the scripts.
- The library is built without whole program optimization. With it, linking a client took minutes.
- A client that compiles assets derives a project from `AssetProject`, which is part of Synesthesia3D.

## 12. How to make common changes

Source files have no licence header.

### Create a client

1. Add the framework to the repository of the client as a git submodule. Copy `samples/HelloShader`, and rename the files and the classes, in the source and in the script.
2. Correct the paths to the framework in the script, in `generate.bat` and in `shaders/shadertoolsconfig.json`, which Visual Studio's shader editor uses.
3. Set your own title (`StartupSettings::WindowTitle`), and supply your own icon with a resource script like the framework's `Framework.rc`, which the sample borrows. The window uses the first icon in the executable.
4. Copy the last lines of `.gitignore`, for the generated files, and the line for `*.bat` of `.gitattributes`.
5. Run `generate.bat`.

### Add a module

1. Derive from `Module`: header in `include/SynesthesiaFramework/modules/`, source in `src/modules/`. Run `generate.bat` afterwards.
2. Take `App&` first, then the modules you depend on, and pass those to `Module`.
3. Do the setup in `Init()` or `OnResourcesLoaded()`. Undo it in `Release()`.
4. If it needs a library, the module owns the library's setup, and clients use the library directly.
5. Build an application without the module, to see that it adds nothing to it.

### Add a source file

1. Put it in the right folder.
2. Run `generate.bat` of the application you are building.
3. Start a `.cpp` with `#include "stdafx.h"`.
4. A public header must compile when included on its own.

## 13. Portability and known issues

Known defects are listed in [KNOWN_ISSUES.md](KNOWN_ISSUES.md).

The window and input code uses SDL3, which also runs on Linux, macOS, Android and iOS. A port would add a sibling of `src/platform/windows/` with the few functions that are there, and SDL's library for that platform. What currently stands in the way:

- `AppWindow::OpenMainWindow()` gives Synesthesia3D a Windows handle;
- ImGui's clipboard functions are its own Windows ones; SDL has portable ones;
- the build is Visual Studio only.
