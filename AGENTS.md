# Instructions for AI agents

The Synesthesia framework: a static library (C++, Windows) with everything an application built on the [Synesthesia3D](https://github.com/iftodebogdan/Synesthesia3D) graphics layer needs besides its own rendering. Its first client is [GITechDemo](https://github.com/iftodebogdan/GITechDemo).

## Start here

1. Read [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) before reading sources: sections 1 to 4, then those your task touches.
2. For why things are the way they are, see GITechDemo's [work journal](https://github.com/iftodebogdan/GITechDemo/blob/main/docs/ai/journal/README.md): the framework was developed there until 2026-12-27.

## Keep the records current

- **Update `docs/ARCHITECTURE.md` in the same change** whenever files, structure, public headers, build rules or behaviour change. If it disagrees with the code, the code wins: fix the document.
- Known defects are in [docs/KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md). Delete an entry when you fix it; add defects you find and do not fix.
- This repository is public. No user names, email addresses or machine-specific paths in documents.

## Rules

- **Nothing here may depend on a client**: no client names, folders, shaders or constants. Client-specific behaviour goes through a virtual function, a callback or a setting.
- **No workarounds for problems of the graphics layer.** Synesthesia3D is a submodule in `graphics/`, with its own `AGENTS.md`. Change it when a clean solution needs that, and ask first if the change is large or touches its public API.
- **Each external library has one owner that sets it up** (section 6 of the architecture document). Wrap a library when that makes it easier to replace or to use, not when the wrapper would only repeat its functions. SDL3 is wrapped: only `src/platform/sdl/` uses it, behind `AppWindow` and `Input`. ImGui is used directly.
- New external libraries come from vcpkg (`vcpkg.json`), not into the repository.
- Optional features are modules, not base classes.
- Prefer a direct call over an extension point that would have one or two users.

## Conventions

- Folder names are lowercase. Public headers go in `include/SynesthesiaFramework/<app|modules|render|utils>/`, sources in the matching folder of `src/`.
- Everything is in the namespace `SynesthesiaFramework`. New macros in public headers start with `SYN_`. Public headers contain no using-directives.
- Code that uses SDL3 goes in `src/platform/sdl/`. Only what SDL3 does not have goes in `src/platform/windows/`. `<windows.h>` and SDL's headers stay out of the public headers.
- The projects are generated from the `*.sharpmake.cs` files, which take every source file in their folders. Run `generate.bat` after adding, moving or deleting one. Never edit a generated project.
- C++20. Warnings are errors.
- C++ headers start with `#pragma once`. Files that shaders include (`.hlsli`) need include guards, because `fxc` ignores it.
- Keep CRLF line endings and UTF-8 BOMs. Git Bash `sed -i` strips CRLF: check after scripted edits.

## Build and verify

```text
samples\HelloShader\generate.bat
MSBuild.exe samples\HelloShader\HelloShader.sln -m -p:Configuration=<Debug|Profile|Release>
```

- After cloning the framework on its own, run `setup.bat` once instead of `generate.bat`. It also fetches Synesthesia3D and sets git options for it.
- A change to the framework needs a build of this sample **and** of the client, in all three configurations. The sample is not part of any client's solution, so it is easily forgotten.
- Run the tests, `samples\HelloShader\build\bin\<configuration>\SynesthesiaFrameworkTests.exe`.
- A fix or a new feature comes with a test that fails without it, if a test can show it.
- The tests do not cover everything, such as input and fullscreen mode. So a change in behaviour is also verified by running the sample and the client, and GITechDemo's render test.

## Changes in more than one repository

- Applications pin a commit of the framework, and the framework pins a commit of Synesthesia3D. When a change here needs one there, commit and push that one first, and move the pin in the same commit as the change. Open one pull request in each: the check "Pinned commit" here waits until the other one is merged.
- Never rewrite published history, because a pinned commit must not disappear.
- Links to other repositories are full GitHub links. Relative ones do not work across submodules there.

## Git

- No commits or pushes unless asked. No AI attribution in commit messages or pull request descriptions (no `Co-Authored-By` or "generated with" lines).
- `main` only takes pull requests that GitHub has built successfully (`.github/workflows/build.yml`).
- The label `merge` means "merge this as soon as the build has passed" (`gh pr create --label merge`). `.github/workflows/merge.yml` then moves `main` forward to the pull request's last commit, unchanged, and starts a build of `main`. Without the label, a pull request is only built and stays open, for example because it is not finished. The label can be added later, and removing it in time stops the merge.
- Do not use GitHub's merge button or its auto-merge: they create new commits, and a pin in another repository would then point at one that is not on `main`. Only pull requests from forks need it, because the job leaves those alone.
- If `main` has moved on in the meantime, that job fails. Rebase the branch, push it with `--force-with-lease`, and move the pins that point to its old commits. `main` takes no merge commits.
