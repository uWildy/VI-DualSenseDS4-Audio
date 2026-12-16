# Building from source

The audio DLL and VISE overlay are separate Windows x64 modules. The audio source in this repository is the retained 0.0.14 engine, and the overlay is 0.6.4.

## Windows

Install LLVM tools (`clang` and `lld-link`) and put them on PATH.

From PowerShell in the repository root:

```powershell
.\build.ps1
```

This creates `VI-DualSenseAudio.dll` and `VI-DualSenseOverlay.asi` in the root. To rebuild the UI only, use `.\build.ps1 -OverlayOnly`. Copy the DLL into the target `mods` directory and the ASI into `plugins`; copy the configuration template from `config/` on first install only.

The Windows build script is provided from the previous source release; the Windows LLVM build was not executed in this packaging environment.

## Linux (overlay only)

The provided build helper uses GCC x86_64, Python 3, libLLVM-19 and GNU binutils with the i386pep emulation. Tested with GCC 14 and GNU ld 2.44.

```bash
bash tools/linux/build-overlay.sh
```

The audio DLL is not built by this helper.

## Automated tests (Linux)

```bash
bash tests/run.sh
```

Tests simulate the VISE callbacks and audio controls, exercise the UI and pure audio synchronization/survey math, and emit `tests/hud.svg`. They do not execute the game or validate physical audio output. See [TESTS.txt](TESTS.txt).

## Distribution

Keep audio and overlay source with the corresponding binaries when redistributing under GPL-3.0. Installation ZIPs contain both binaries, default INI, instructions, checksums and the corresponding source/build scripts. No game or VODKA binaries are required in this repository.
