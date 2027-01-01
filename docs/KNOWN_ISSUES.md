# Known issues

Defects waiting to be fixed. **Delete an entry when you fix it**, and add the ones you find.

Unless an entry says otherwise, it was found by reading the code and has **not been reproduced**, and its suggested fix is untried. Confirm the problem before changing anything. How the surrounding code works is in [ARCHITECTURE.md](ARCHITECTURE.md). Synesthesia3D has [its own list](https://github.com/iftodebogdan/Synesthesia3D/blob/main/docs/KNOWN_ISSUES.md).

| Where | Problem | Suggested fix |
|---|---|---|
| `AppWindow::CaptureMouse()` | when alt-tab ends looking around, the cursor appears in the middle of the window instead of where it was. Seen in the input tests, not investigated | |
| `AppWindow`, borderless mode | the window keeps its size when the resolution of the desktop changes, so it is larger or smaller than the screen then. Seen | SDL only sends `SDL_EVENT_DISPLAY_DESKTOP_MODE_CHANGED`. Adapt the size there, but not in exclusive fullscreen mode |
| `App::UpdateSupportedDisplayModes()` | after a Remote Desktop session or a reset of the graphics card, fullscreen mode uses 60 Hz although the display can do more. The refresh rate from the shorter list is kept as if the user had chosen it. Seen | remember what the user chose, and look for that in the new list |
| `CreateGaussianFilter()` | the filter is narrower than asked for: `r` is the distance along the diagonal, so the standard deviation is `stdDev` divided by the square root of 2 | `r = x` |
