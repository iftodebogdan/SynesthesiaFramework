# SDL3

The official Windows binaries and headers of [SDL](https://www.libsdl.org/). The framework uses them for its window, fullscreen modes and input.

| | |
|---|---|
| Version | 3.4.22 |
| Source | `SDL3-devel-3.4.22-VC.zip` from the [release page](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.22) |
| SHA-256 of the zip | `8e2abf2c6a0d91593b1cc9af6da5368f916da7fc8defae1bb1921247ba30954b` |

- `include/` is unchanged.
- `bin/` has the unchanged 64-bit DLL under a new name, from when the 32-bit version was next to it.
- `lib/` has an import library for that name. It is generated, because an import library contains the name of its DLL.

The zip also has the debug information (`SDL3.pdb`), should you ever need to step into SDL.

## Updating

1. Download the zip for the new version and compare its SHA-256 with the one on the release page.
2. Replace `include/SDL3`, `LICENSE.txt` and the DLL.
3. Open Visual Studio's Developer PowerShell in this folder and generate the import library:

   ```powershell
   $names = dumpbin /nologo /exports bin\x64\SDL3_x64.dll | ForEach-Object { if ($_ -match '^ +\d+ +\w+ +[0-9A-F]{8} (\w+)') { $Matches[1] } }
   @('EXPORTS') + $names | Set-Content SDL3_x64.def
   lib /nologo /def:SDL3_x64.def /name:SDL3_x64.dll /machine:x64 /out:lib\x64\SDL3_x64.lib
   Remove-Item SDL3_x64.def, lib\x64\SDL3_x64.exp
   ```

4. Update the table above.
