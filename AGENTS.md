# Instructions for AI agents

The Synesthesia framework: a static library (C++, Windows) with everything an application built on the Synesthesia3D engine needs besides its own rendering. Its first client is GITechDemo.

## Start here

Read [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) before reading sources: sections 1 to 4, then those your task touches.

## Keep the records current

- **Update `docs/ARCHITECTURE.md` in the same change** whenever files, structure, public headers, build rules or behaviour change. If it disagrees with the code, the code wins: fix the document.
- Known defects are in [docs/KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md). Delete an entry when you fix it; add defects you find and do not fix.
- These documents are written for a public repository. No user names, email addresses or machine-specific paths.

## Rules

- **Nothing here may depend on a client**: no client names, folders, shaders or constants. Client-specific behaviour goes through a virtual function, a callback or a setting.
- **No workarounds for engine problems.** The engine is a submodule in `external/Synesthesia3D`, with its own `AGENTS.md`. Change it when a clean solution needs that, and ask first if the change is large or touches its public API.
- **Each external library has one owner that sets it up** (section 6 of the architecture document). Wrap a library when that makes it easier to replace or to use, not when the wrapper would only repeat its functions. SDL3 is wrapped: only `src/platform/sdl/` uses it, behind `AppWindow` and `Input`. ImGui is used directly.
- Optional features are modules, not base classes.
- Prefer a direct call over an extension point that would have one or two users.

## Conventions

- Folder names are lowercase. Public headers go in `include/SynesthesiaFramework/<app|modules|render|utils>/`, sources in the matching folder of `src/`.
- Everything is in the namespace `SynesthesiaFramework`. New macros in public headers start with `SYN_`. Public headers contain no using-directives.
- Code that uses SDL3 goes in `src/platform/sdl/`. Only what SDL3 does not have goes in `src/platform/windows/`. `<windows.h>` and SDL's headers stay out of the public headers.
- A new source file goes into `SynesthesiaFramework.vcxitems` **and** its `.filters` file. Files in `src/platform/windows/` go into `SynesthesiaFramework_win.vcxproj` and its `.filters` file.
- C++14. Warnings are errors.
- C++ headers start with `#pragma once`. Files that shaders include (`.hlsli`) need include guards, because `fxc` ignores it.
- Keep CRLF line endings and UTF-8 BOMs. Git Bash `sed -i` strips CRLF: check after scripted edits.

## Build and verify

```text
MSBuild.exe samples\HelloShader\HelloShader.sln -m -p:Configuration=<Debug|Profile|Release> -p:Platform=<Windows_x64|Windows_x86>
```

- A change to the framework needs a build of this sample **and** of the client, in all three configurations on both platforms. The sample is not part of any client's solution, so it is easily forgotten.
- There are no automated tests. A change in behaviour is verified by running the sample and the client.

## Git

No commits or pushes unless asked. No AI attribution in commit messages or pull request descriptions (no `Co-Authored-By` or "generated with" lines).
