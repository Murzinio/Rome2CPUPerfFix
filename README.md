# Rome 2 CPU Performance Fix

Source code for the Total War: ROME 2 CPU performance mod: a `dinput8.dll` that the game loads at
startup and that patches the engine in memory. No game files are changed.

## C++23 migration progress

**0 of 5 phases verified** · **24 of 24 original C modules mechanically ported to C++23 and independently reviewed; integrated at `500d20e`, plus the existing `reshade.cpp`** · [Migration plan](docs/cpp-migration.md)

| Phase | Status | Completion criteria |
|---|---|---|
| 0 · Baseline | 🟧 Blocked (historical Steam-only evidence; strict three-build validation deferred to release) | Reproduce the original DLL and record test results |
| 1 · Build infrastructure | 🟧 Blocked (strict three-build validation deferred to release; current Steam development checks are complete) | Verify mixed C/C++23 builds and mutation tests |
| 2 · Pilot | 🟦 In progress (pilot pattern accepted; strict three-build pilot checks pending) | Port `tilescan` 1:1 and catch all five mutations |
| 3 · Full 1:1 port | 🟦 In progress (24 of 24 ports integrated and independently reviewed at `500d20e`; Steam development validation complete; strict beta/GOG release validation and live campaign/battle comparison pending) | Account for all 24 modules and verify behaviour in game |
| 4 · Modernization | ⬜ Pending | Apply modern C++ where useful and recheck against the verified port |

## Downloads

Download the ready-made DLL:
- Steam Workshop: https://steamcommunity.com/sharedfiles/filedetails/?id=3826423359 (after subscribing, run `install.bat` in the mod's folder)
- or build it yourself (below)

Upstream credit:
Created with the help of AI (Claude by Anthropic). Tested in game by JGdaCaesar.

The mod does not appear in the game launcher's mod list: it is a DLL in the game folder, not a `.pack` mod. It is
active whenever `dinput8.dll` is in the game folder; the STATUS lines in `rome2fix.log` show which fixes are on.

Version 1.1 adds faster loading (a Divide et Impera save: 38 s with 1.0, 20 s with 1.1 on the test PC; see the
player README for all measurements). Version 1.2 also supports the "pantheon" beta and makes `rome2fix.log`
easier to read. Version 1.3 keeps `rome2fix.log` small, answers more missing-file checks while loading, and carries
the game side of the separate DLSS add-on "Upscaling and Framegen for Rome II" (NVIDIA DLSS Super Resolution and
Frame Generation): it only starts when the add-on's `FrameBridge` folder is in the game folder, otherwise none of it
runs. The add-on's 64-bit helper is its own repository: https://github.com/JSa25/TotalWarUpscalingFramegen
Version 1.4 fixes naval battles with the add-on below native resolution: the ships' selection markers and wake foam,
and the water's reflections. Version 1.5 brings the add-on's DLSS closer to a native integration (the pixel shaders'
camera follows the sub-pixel jitter, NVIDIA's mip bias below native size, AMD FidelityFX RCAS sharpening of the DLSS
output, the DLSS preset choice), fixes the tone mapper's exposure, the land water's reflections, the terrain's
virtual-texture page requests and shadow maps below native size, supports the GOG version, and adds `rome2fix.ini`
for switching parts off. Version 1.6 links the add-on into ReShade (`rslink.cpp`): ReShade wraps the game's swapchain,
so the bridge now hands frames over from under ReShade's wrapper, runs ReShade's effects at its HUD-less point (after
DLSS, before the UI) and gives ReShade the scene depth with the camera's direction and near / far distances.
Version 2.2 ports the Attila Engine Performance Fix's battle work: the unit card panel drawn from a cache (2.3: its
place on screen comes from the game's own draw records; in 2.2 the cards were not shown), the soldiers' draw lists sorted on four threads, Culling (small parts of distant soldiers not drawn; Light by default), a guard
against the sound engine's null-buffer crash in huge battles, the F8 panel without the add-on, and one engine fix per
game. Version 2.4 adds Total War Mod Manager (`modmanager/`, from the Attila fix's 7.6), which takes the place of CA's
launcher so Steam's Play opens it, and the Attila fix's guard against a Present called again inside itself (a Steam
overlay crash).
Version 2.5 rebuilds the 32-bit `dinput8.dll` on the design of the Attila Engine Performance Fix 7.7: every game
function a fix relies on is named in its source (`//@` lines), checked against all three game builds by
`tools/sites.py`, and each fix has a test that runs it against the game's own code and copies of it with one line
broken, which the test must catch. The DLL needs no C runtime. It also supports Sol Invictus's 64-bit Rome 2
(1.0.9.2): the Workshop item's `64bit` folder holds `rome2fix64.dll` (the same fixes on the translated game, without
the DLSS add-on and the Lua scripts for now) and `version.dll` (the loader that starts it), and `install.bat` copies
them into 64-bit Rome 2's folder. Their source is not in this repository yet: it rests on how Sol Invictus's 64-bit
Rome 2 works inside, and goes public once he agrees. Total War Mod Manager (`modmanager/`) is the rewritten one shared
with the Attila fix, with a 32-bit | 64-bit switch and a button for 64-bit Rome 2's own window.

## What each file does

| File | What it does |
|---|---|
| `src/main.cpp` | Entry point: Windows loads this `dinput8.dll` with the game's DLL, before the game's own start-up code; the six dinput8 exports go on to Windows' own `dinput8.dll`; installs the fixes, `rome2fix.ini`, the STATUS lines in `rome2fix.log` |
| `src/base.cpp`, `src/base.h` | What every fix uses: the game module, the log, and the one way game code is found (the `//@` sites, byte-checked) and changed. C library calls only from what `ntdll.dll` exports |
| `src/*.sites.h` | Written by `tools/sites.py` from each fix's `//@` lines: the address and a byte hash of every game function the fix touches, per build (Steam 69CE2041, "pantheon" beta 6AB978BD, GOG 6A564E92). A fix whose bytes do not match skips itself and says so in `rome2fix.log` |
| `src/frame.cpp` | One hook on the game's main loop: frame count, the end of a load, the fixes' once-a-frame checks; `fps_log.csv` while `fps_on.txt` is in the game folder |
| `src/tilescan.cpp` | The tile feedback scan: runs of identical entries counted in one step, same counters and list order |
| `src/round.cpp` | About 1,200 x87 float-to-integer conversions that switch the rounding mode, rewritten with `fisttp` / SSE4.1 `roundss` |
| `src/sort.cpp` | Two render-list sorts as key extraction plus radix sort (same order), and the soldiers' draw lists sorted on up to 4 threads |
| `src/fileio.cpp` | Loading: `.pack` files read through the Windows file cache; the unpacked save read through a 64 KB buffer |
| `src/strfix.cpp` | Loading: four string helpers with 16-byte compares and `memcpy`, same results |
| `src/attrcache.cpp` | Loading: missing loose-file folders remembered (cleared when a watched folder changes) |
| `src/soundguard.cpp` | A sound without a buffer is left out of the mix for that moment instead of crashing the game |
| `src/cull.cpp` | Culling: small parts of far-away soldiers not drawn (Light by default) |
| `src/heap.cpp`, `src/heap.h` | The game's allocator with 8 pools (opt-in, off by default), on `third_party/dlmalloc` |
| `src/uicache.cpp` | Battle UI cache: the unit cards (`cards_panel`) drawn from a cache about 15 times a second and on input |
| `src/gfx.cpp`, `src/gfx.h` | The game's renderer as the Direct3D parts use it: device, swap chain and window read from the game's own renderer object; nothing of Windows' D3D11 / DXGI is hooked |
| `src/panel.cpp`, `src/panel.h` | The F8 panel (Culling, What's new, the add-on's page), its pop-ups, the FPS counter and the main-menu label |
| `src/menuver.cpp` | Tells the panel when the game's menus are up, for the "Engine Fix 2.5" label |
| `src/addon.cpp`, `src/addon.h` | The DLSS / FSR add-on's game side (only with `<game>\FrameBridge\helper64.exe`): render size, sub-pixel jitter, the HUD-less point |
| `src/helper.cpp`, `src/fgb_proto.h` | The add-on's helper side: starts `helper64.exe` and hands it every frame through shared textures and fences |
| `src/motion.cpp`, `src/fgb_motion_api.h` | Motion vectors of moving models (soldiers, horses, campaign models, plants) for the add-on |
| `src/reshade.cpp` | ReShade's effects at the add-on's HUD-less point, with the scene depth |
| `src/script.cpp` | For modders: loose Lua scripts (`lua_ext` folder) and a Lua console inside the game's own Lua |
| `src/plugins.cpp` | Loads `<game>\plugins\*.dll` in name order once all fixes are in |
| `src/diag.cpp`, `src/memwatch.cpp` | `rome2fix.log` (kept under 1 MB), system lines, crash records and a minidump, the address-space watch |
| `src/update.cpp` | New versions from the Steam Workshop copy, and Steam's Play opening Total War Mod Manager (files only, no network) |
| `src/*.bc.h` | Compiled shaders, written by `tools/*_gen.c` from the HLSL there, so the game needs no shader compiler |
| `src/version.h`, `src/dinput8.def`, `src/dinput8.rc`, `src/ntdll_crt.def` | Version, the exports, the version resource, the C functions taken from `ntdll.dll` |
| `tests/` | One test per fix (see Tests) |
| `tools/` | `sites.py` (the address tables), `asm.py`, `xref.py`, `gamefile.py` (reading the game's code), `contract.py` (the new DLL against the old one), the shader generators |
| `third_party/` | dlmalloc 2.8.6 (public domain) and ReShade's add-on API headers (v6.8.0, unchanged) |
| `modmanager/` | Total War Mod Manager: its own `build.sh` and README; parts come from Sol Invictus's 64-bit Attila (MIT, `modmanager/SOL_INVICTUS_MIT.txt`) |

The developer build adds measuring tools (timing probes, A/B switches); they are not part of this
source or of the released DLL.

## Building

You need [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (the release used: 20261006, UCRT,
x86_64 host), with its `bin` folder on `PATH`. Then run:

```
build.bat
```

The DLL lands in `build\dinput8.dll`. Repeated builds with the same llvm-mingw version are
reproducible, but the current C++23 fork is not the upstream released C DLL. The current fork's
unreleased 484864-byte DLL has SHA-256
`6ca71083d93eac84e5fa1b1e056845adaa5f7a2137d7f2c1f39750b5d4e7de71`; the digest in
[dinput8.dll.sha256](dinput8.dll.sha256) remains the upstream released C hash
`670cdbd08d56d095f28db49b51fc23cc1a6cdb00f0261ce2e5ac7bc8ea9c47ea`. Always build under
the name `dinput8.dll`: the name is stored inside the file.

### Automated builds

Every commit is also built on GitHub's own machines by
[.github/workflows/build.yml](.github/workflows/build.yml), with the compiler downloaded from its
official release (checksum pinned). The run then compares the SHA-256 of that DLL with
[dinput8.dll.sha256](dinput8.dll.sha256), the upstream released C hash, and fails if they differ.
CI still checks that upstream digest and will reject the changed C++ fork DLL; neither CI nor the
digest was edited for the migration. Open the latest run under **Actions**: its summary shows both
hashes. Builds also carry a signed build attestation
(`gh attestation verify dinput8.dll -R JSa25/Rome2CPUPerfFix`).

The Nexus Mods file is uploaded by [.github/workflows/nexus.yml](.github/workflows/nexus.yml) (started by hand):
it builds the DLL the same way, stops unless the hash matches the upstream released C hash, zips it with
`Rome2CPUPerfFix_README.txt` and adds it to the Nexus file as a new version.

## Tests

`sh build.sh` (Git Bash, with llvm-mingw at the path set in it) checks every address table against the three game
builds, runs each fix's test in `tests/` on all three game files, then builds copies of each fix with one line
broken and checks that its test fails on each, and finally builds the DLL and loads it as the game would (the game
DLL mapped, and the Steam game DLL started from a private copy). The tests run the game's own code next to the
replacements and compare the results. They need your copies of the game's `empire.retail.dll` (not included here;
`GAME=`, `BETA=`, `GOG=` give their paths).

For development on a machine with only the Steam build, set `STEAM_ONLY=1`, `GAME=` to the Steam
`empire.retail.dll`, and `STEAMDIR=` to the Steam game folder before running `sh build.sh`. `STEAMDIR`
supplies the private DLL copy used by the late/normal loader checks and the default `data\data.pack`
location; set `PACK=` to override that pack file. The opt-in run verifies the Steam column of each
committed site table without writing anything, runs every test and broken copy once on the Steam file,
and skips the beta / GOG fixture checks and loader modes. The default remains the strict three-build
run; three-build validation is deferred to release. At `500d20e`, the 24-port build passed all five
Steam loader modes (mapped, ini, again, late, normal) and the 2.4 contract checks in mapped/ini/normal
modes (STATUS, marker 25, all five old exports retained, nine total). Steam development validation is
complete: all 22/22 clean tests passed, all 188 `build.sh` broken invocations were caught (187 unique
cases because `strfix` mutation 5 is repeated verbatim), and all 24/24 addon mutations were caught.
There were 212 executions covering 211 distinct cases. Logs were audited; some intentional broken
variants were caught by exceptions rather than assertions. The runs were split across clean snapshots
`3797061` for 20 programs, `4aadf4a` for the addon, and `500d20e` for the cull and final DLL, with the
same relevant source inputs as the final tree verified; this was not a single uninterrupted full run.
The cull clean test passed with 12/12 mutations caught. Strict beta/GOG release validation and the live
campaign/battle comparison before modernization remain pending.

## License

See [LICENSE](LICENSE).

## Third-party notices

The DLSS sharpening pass in `tools/helper_gen.c` (compiled into `src/helper.bc.h`) follows AMD FidelityFX Robust Contrast Adaptive Sharpening (RCAS), used under
the MIT licence:

```
Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```

The headers in `third_party/reshade/` are ReShade's add-on API (https://github.com/crosire/reshade, v6.8.0), copyright (C) 2021
Patrick Mours, used unchanged under their licence (SPDX-License-Identifier: BSD-3-Clause OR MIT; the notice is in
each file).

`third_party/dlmalloc/malloc-2.8.6.c` is Doug Lea's malloc, released to the public domain (CC0).
