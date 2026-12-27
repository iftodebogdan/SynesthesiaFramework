# SDL3

The official Windows binaries and headers of [SDL](https://www.libsdl.org/). The framework uses them for its window, fullscreen modes and input.

| | |
|---|---|
| Version | 3.4.22 |
| Source | `SDL3-devel-3.4.22-VC.zip` from the [release page](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.22) |
| SHA-256 of the zip | `8e2abf2c6a0d91593b1cc9af6da5368f916da7fc8defae1bb1921247ba30954b` |

- `include/` is unchanged.
- `bin/` has the unchanged DLLs under new names. With the architecture in the name, the 32-bit and 64-bit versions of a program can be in the same folder.
- `lib/` has import libraries for those names. They are generated, because an import library contains the name of its DLL.

The zip also has the debug information (`SDL3.pdb`), should you ever need to step into SDL.

## Updating

1. Download the zip for the new version and compare its SHA-256 with the one on the release page.
2. Replace `include/SDL3`, `LICENSE.txt` and the two DLLs.
3. Open Visual Studio's Developer PowerShell in this folder and generate the import libraries:

   ```powershell
   foreach ($arch in 'x64', 'x86')
   {
       $names = dumpbin /nologo /exports bin\$arch\SDL3_$arch.dll | ForEach-Object { if ($_ -match '^ +\d+ +\w+ +[0-9A-F]{8} (\w+)') { $Matches[1] } }
       @('EXPORTS') + $names | Set-Content SDL3_$arch.def
       lib /nologo /def:SDL3_$arch.def /name:SDL3_$arch.dll /machine:$arch /out:lib\$arch\SDL3_$arch.lib
   }
   Remove-Item SDL3_*.def, lib\*\*.exp
   ```

4. Update the table above.
