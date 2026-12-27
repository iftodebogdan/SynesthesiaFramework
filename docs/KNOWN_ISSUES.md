# Known issues

Defects waiting to be fixed. **Delete an entry when you fix it**, and add the ones you find.

Unless an entry says otherwise, it was found by reading the code and has **not been reproduced**, and its suggested fix is untried. Confirm the problem before changing anything. How the surrounding code works is in [ARCHITECTURE.md](ARCHITECTURE.md). The engine has [its own list](../external/Synesthesia3D/docs/KNOWN_ISSUES.md).

| Where | Problem | Suggested fix |
|---|---|---|
| `RendererD3D9::BeginFrame()` in the engine | after a Remote Desktop session is disconnected and connected again, the picture stops for good, although the program keeps running. `TestCooperativeLevel()` keeps returning `D3DERR_DEVICELOST`, so the device is never reset. Reproduced; another program can create a device in the same session | needs a change in the engine: create a new Direct3D object and device |
| Debug builds | the Visual Leak Detector bundled with the engine can crash in its own startup, before any framework code runs. Seen once in about 18 launches on x64 | needs a change in the engine |
