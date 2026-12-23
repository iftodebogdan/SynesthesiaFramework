# Known issues

Defects waiting to be fixed. **Delete an entry when you fix it**, and add the ones you find.

Unless an entry says otherwise, it was found by reading the code and has **not been reproduced**, and its suggested fix is untried. Confirm the problem before changing anything. How the surrounding code works is in [ARCHITECTURE.md](ARCHITECTURE.md). The engine has [its own list](../external/Synesthesia3D/docs/KNOWN_ISSUES.md).

| Where | Problem | Suggested fix |
|---|---|---|
| `FrameworkWin::Run()` | Profile and Release builds close `stdout` when loading ends, so any later write to `std::cout` ends the process with 0xC0000409. Reproduced | reopen the streams on `NUL` instead of closing them |
| `Model::Init()` | a texture that something else has already loaded is found by `FindTexture()` and left out of `TextureList`, but its handle is then looked up only in that list. Debug asserts, the other builds leave the material without the texture | use the handle that `FindTexture()` returned, and don't own that texture |
| `App::BuildSupportedResolutionList()` | duplicates are only detected for modes in the back buffer's format, so modes in other formats are listed once per refresh rate | skip modes in other formats, as `BuildSupportedRefreshRateList()` does |
| `App::BuildSupportedRefreshRateList()` | descriptions have room for three digits, so a display with a refresh rate of 1000 Hz or more fails in `sprintf_s` | a larger buffer |
| `App::~App()` | the descriptions in the resolution and refresh rate lists are never deleted | store them as `std::string` |
| `FlyCameraModule::Update()` | looks around by putting the cursor back in the middle of the window every frame and measuring how far it got from there. This breaks over Remote Desktop. Reported by a user of the application, not investigated | measure the movement between frames, or use relative mouse input |
| `PerlinNoise.h` | defines a macro with the generic name `SAMPLE_SIZE` in a public header | make it a constant of the class |
| Debug builds | the Visual Leak Detector bundled with the engine can crash in its own startup, before any framework code runs. Seen once in about 18 launches on x64 | needs a change in the engine |
