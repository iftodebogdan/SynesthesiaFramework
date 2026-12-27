# Known issues

Defects waiting to be fixed. **Delete an entry when you fix it**, and add the ones you find.

Unless an entry says otherwise, it was found by reading the code and has **not been reproduced**, and its suggested fix is untried. Confirm the problem before changing anything. How the surrounding code works is in [ARCHITECTURE.md](ARCHITECTURE.md). The engine has [its own list](https://github.com/iftodebogdan/Synesthesia3D/blob/main/docs/KNOWN_ISSUES.md).

| Where | Problem | Suggested fix |
|---|---|---|
| Debug builds | the Visual Leak Detector bundled with the engine can crash in its own startup, before any framework code runs. Seen once in about 18 launches on x64 | needs a change in the engine |
| `AppWindow::CaptureMouse()` | when alt-tab ends looking around, the cursor appears in the middle of the window instead of where it was. Seen in the input tests, not investigated | |
