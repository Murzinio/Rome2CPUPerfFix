# Incremental C++23 migration

**Goal** — Use modern C++ to make ownership, bounds and engine interfaces
explicit in the 32-bit DLL. Preserve behaviour, binary interfaces and upstream
mergeability. Measure performance work separately using the
[battle performance plan](battle-performance.md).

First validate the C++23 build and tests. Then port the entire DLL 1:1, one
module at a time. Start modernization only after verifying the complete port.
This gives us a clean baseline for isolating language and ABI regressions
from later design changes.

Historical baseline at `e2ff32d`: the DLL had 24 C translation units and one
C++17 unit (`reshade.cpp`), about 8,200 implementation lines in total. Of 30
headers, 17 were generated site tables and five contained shader bytecode.
Keep tests in C where practical. Leave the mod manager, vendored code and
shader generators alone. Change build and test tooling only as needed for
mixed-language support. The current integrated results are recorded separately
below.

## Invariants for every change

- Keep the i686 llvm-mingw target, optimization and warning settings, custom
  DLL entry point, export definitions and `-nostdlib` link. Use `-std=c++23` with
  `-fno-exceptions -fno-rtti -fno-threadsafe-statics`. Verify the resulting
  DLL imports and startup code. A host test linking the CRT can hide problems.
- Use guarded `extern "C"` declarations at C boundaries. Preserve x86 calling
  conventions, symbol spelling used by assembly, register and stack contracts,
  packing, alignment and floating-point state. C linkage alone guarantees none
  of the calling convention or layout details.
- Prefer constant initialization, explicit startup and shutdown, and scoped
  ownership for local resources. Avoid global constructors, exit destructors,
  dynamically initialized local statics and implicit runtime dependencies.
  Keep allocation and deallocation in the same allocator domain.
- Preserve `//@` annotations, site validation and unsupported-build behaviour.
  Never edit generated tables or bytecode by hand. Keep algorithms, execution
  order, logging, configuration and thread scheduling unchanged during porting.
- Keep filenames and directory layout stable apart from extension changes.
  Separate mechanical conversion, refactoring and optimization into independently
  revertible commits. Avoid whole-file reformatting.

## Work order

### Updating the [README tracker](../README.md#c23-migration-progress)

Update the tracker in the same commit that closes each phase, even when one
worker handles several phases. Mark the current row 🟦 In progress when work
starts. After its checks pass, mark it ✅ Verified, increment the phase count
and mark the next row 🔜 Next. If a required check cannot run, use 🟧 Blocked
and name the missing check. Leave future phases ⬜ Pending.

Record the checks and results under the relevant phase here. Update the module
count after each verified 1:1 port, including the pilot. Exclude the existing
ReShade C++ unit and document any retained C modules separately. Modernizing
an already ported module does not increment the count.

### 0. Record the baseline — build owner

The phase 0 and phase 1 evidence below is historical baseline and build-
infrastructure evidence, not the current 24-port result.

- [x] Record commit, compiler version, environment, DLL hash, PE architecture,
      entry point, exports, imports and test results. Build twice from clean
      outputs with [build.bat](../build.bat) and compare hashes.
- [ ] Run [build.sh](../build.sh) with the three local `empire.retail.dll`
      inputs (`GAME`, `BETA`, `GOG`). Check the compiler path, Python dependencies
      and external test fixtures first. Record unavailable checks and pre-existing
      failures. Keep game binaries and local paths out of commits.
      **Partially verified 2026-12-20 on Steam via opt-in `STEAM_ONLY=1`**
      (see evidence below). The strict three-build run remains deferred to
      release: no local beta 6AB978BD or GOG 6A564E92 fixtures on this machine,
      and game binaries are not downloaded. The default (no `STEAM_ONLY`) path
      still stops at "the three empire.retail.dll files are needed".
- [x] Resolve the fork's checksum policy before accepting a changed DLL.
      [CI](../.github/workflows/build.yml) compares against the upstream release
      digest. Preserve that reference separately if adopting a fork digest.
      Require reproducible builds and review before updating any expected hash.

**Evidence (2026-12-20, commit `0b1dd16`)** — llvm-mingw 20261006 UCRT x86_64
(clang 23.1.3, i686 target), downloaded from the CI-pinned release URL with its
pinned SHA-256 verified, kept outside the repo; Windows, Git Bash, PowerShell
7.7.1, Python 3.15.3 + capstone 5.0.7. Two clean `build.bat` runs (reshade.cpp
still at `-std=c++17`) produced byte-identical DLLs, SHA-256
`670cdbd08d56d095f28db49b51fc23cc1a6cdb00f0261ce2e5ac7bc8ea9c47ea`, exactly the
released digest in [dinput8.dll.sha256](../dinput8.dll.sha256): the build is
reproducible and matches upstream, so no fork digest is adopted and the CI
check is preserved unchanged. PE: COFF-i386, image base `0x10000000`, fixed
timestamp, entry point RVA `0x1EB0` = `DllMain@12` (custom entry, `-nostdlib`),
9 exports as in `src/dinput8.def` (six dinput8 + `fgb_motion_vectors`,
`fgb_state`, `fgb_d3d11_original`), imports only `ntdll.dll`, `KERNEL32.dll`,
`USER32.dll`, `ADVAPI32.dll`, `GDI32.dll` — no C runtime DLL. Also measured for
phase 1: `src/reshade.cpp` compiles to a byte-identical object under `-std=c++17`
and `-std=c++23` with this compiler, so the C++23 switch alone does not change
the DLL digest.

**Evidence (2026-12-20, Steam validation via opt-in `STEAM_ONLY=1`)** — the
Steam game folder's `empire.retail.dll` (timestamp `0x69CE2041`, verified)
was used as the sole fixture. `tools/sites.py` gained a `STEAM_ONLY=1` mode
that loads only the Steam file and verifies each `//@` line's Steam rva, hash
and length against the committed headers (107 sites across 17 headers, all
matching; beta/GOG columns never touched, nothing written). `build.sh` gained
the same opt-in: it requires only `GAME=`, rejects a non-69CE2041 timestamp,
runs each test once on the Steam file, skips the beta/GOG loader modes, and
leaves the default strict three-build path unchanged. Negative guards verified:
wrong-timestamp fixture rejected, header drift detected, site missing from
extra header detected, `STEAM_ONLY=1` without `--check` refuses to write.

Full suite inside the shared test lock (2026-12-20 21:09–21:14): **21 of 22
tests passed** on the Steam file. Two pre-existing failures, neither caused by
the `STEAM_ONLY` changes: (1) `panel` — 39 WARP frame-hash mismatches
(`D3D_DRIVER_TYPE_WARP` output differs on this machine from the hardcoded
"proved one" hashes); (2) `helper` mutation 15 NOT CAUGHT — the mutation
removes a check in `fgb_fallback_present` (`src/helper.c:967`) that
`tests/helper_test.c` never exercises (pre-existing coverage gap). Mutation
totals: 172 of 188 `broken` lines caught, 1 not caught (helper 15), 15 not run
(panel test failed first); all 24 `addon_broken.py` cases caught.

DLL + loader + contract run (`ONLY=dll STEAM_ONLY=1`, inside the lock,
21:17:34–21:17:45): **all five loader modes passed** (mapped, ini, again,
late, normal). Contract with the released 2.4 DLL (SHA-256 `1bbaf0b2…`,
downloaded from the official upstream release, version marker 24, and kept
outside the repository): STATUS blocks match in all three modes (mapped:
all 8 fixes on; ini: 6 of 8; normal: all 8 on), version marker 25 ≥ 24, all
five old exports present in the new DLL (nine total). `tools/contract.py`'s
hardcoded objdump path was fixed to derive from `CC`/`OBJDUMP`. Both production
build paths produce the released SHA-256
`670cdbd08d56d095f28db49b51fc23cc1a6cdb00f0261ce2e5ac7bc8ea9c47ea`:
`build.bat` and the `build.sh` DLL step agree byte-for-byte. PE verified:
entry RVA `0x1EB0`, image base `0x10000000`, imports only ntdll / KERNEL32 /
USER32 / ADVAPI32 / GDI32 (no CRT).

### 1. Establish mixed C and C++23 builds — one owner for shared files

- [x] Teach both build scripts to resolve each module to exactly one source.
      Build separate objects with clang for C and clang++ in C++23 mode for C++, including
      test dependencies. Keep the existing DLL link step. Use unique object
      paths per test and mutation because the shell script runs tests in parallel.
- [x] Update [sites.py](../tools/sites.py) and the shell script's filtered
      checks to discover both extensions and derive the same header names.
      Compare site counts, names, addresses, hashes and lengths to baseline.
      **Verified 2026-12-20 on Steam via `STEAM_ONLY=1`:** 107 sites across 17
      headers match the committed tables exactly (names, Steam RVAs, hashes,
      lengths). The three-build comparison remains deferred to release (no local
      beta/GOG fixtures); the derivation change was also verified equivalent for
      all 24 existing sources.
- [x] Preserve the source language of each deliberately broken copy. A mutation
      must change the intended line, compile, run and fail its behavioural check.
      A failed compilation does not count as a caught mutation.
      **Verified 2026-12-20 on Steam:** 172 of 188 `broken` mutations caught
      behaviourally; helper mutation 15 NOT CAUGHT (pre-existing test coverage
      gap in `fgb_fallback_present`); 15 panel mutations not run (panel test
      fails on this machine's WARP output). All 24 addon cases caught. The
      three-build mutation run remains deferred to release.
- [x] Make shared headers usable from both languages. Account for the existing
      ReShade C declarations and the direct inclusion of `helper.c` by
      [addon_test.c](../tests/addon_test.c). Plan a C-compatible test seam
      before moving that source to C++.
- [ ] Keep all 24 C modules unchanged. Compile the existing ReShade unit in
      C++23 mode with the pinned compiler. Verify both production build paths,
      the full test suite and the DLL's runtime dependencies before the pilot.
      Check individual library features against the actual DLL link as needed.
      **Partially verified 2026-12-20 on Steam via `STEAM_ONLY=1`:** all 24 C
      modules unchanged (no source edits); ReShade compiles at `-std=c++23`;
      both production build paths (`build.bat` and `build.sh` DLL step) produce
      the released SHA-256 `670cdbd…`; DLL imports verified (no CRT). The full
      test suite on Steam: 21/22 passed — `panel` fails on this machine's WARP
      output (pre-existing) and `helper` mutation 15 is not caught (pre-existing
      coverage gap). Three-build suite run remains deferred to release.

**Evidence (2026-12-20, on top of the phase 0 baseline `3fe18d7`)** —

What changed: `build.sh` gains `src1` (a module is exactly one of `src/<name>.c` /
`src/<name>.cpp`, never both; either name resolves to the one that exists) and
`compile` (C with clang, C++ with clang++ `-std=c++23 -fno-exceptions -fno-rtti
-fno-threadsafe-statics`); `t` and `broken` now build each source to its own object
under `build/obj/<test>/` and `build/obj/broken_<test>_<n>/` (unique per test and
mutation, since the full run builds tests in parallel) and link with clang++ when
any object is C++. The DLL link step is unchanged; the DLL step's compile loop
resolves each CORE module through `src1`. `BIN` is overridable so the pinned
llvm-mingw can live outside the repo. `build.bat` does the same resolution with
`if exist` and compiles reshade.cpp at `-std=c++23`. `tools/sites.py` discovers
`.c` and `.cpp` and derives the header name with `os.path.splitext` (the same
name for either extension); the filtered `ONLY=` check resolves through `src1`.
Broken copies keep their source's extension and language in `broken()` and
`tests/addon_broken.py`, which also compiles per-language objects now.
`src/base.h`, `src/gfx.h`, `src/panel.h`, `src/heap.h` gained `extern "C"` guards
(`addon.h` already had them). `fgb_proto.h`'s `_Static_assert` and the static
`.sites.h` / `.bc.h` tables need no guards: clang++ 23 accepts `_Static_assert`
in C++23 mode cleanly under `-Wall -Wextra -Werror` (verified), and static tables
have internal linkage in both languages. reshade.cpp's own
`extern "C" void say(const char *fmt, ...);` declaration is unchanged and still
matches the guarded `base.h`.

The original test-seam plan for [addon_test.c](../tests/addon_test.c) directly
included `../src/helper.c` with every `fgb_*` renamed to `real_fgb_*`. The
integrated port uses `tests/helper_shim.cpp`: a small C++ shim keeps the
`#define` + `#include` of `helper.cpp` and exposes the `real_fgb_*` entry points
with C linkage, so the unchanged C test links the shim and helper's own object.
This supersedes the historical direct-include plan.

Checks run (pinned llvm-mingw 20261006, SHA-256 verified against the CI pin,
kept outside the repo; CPU-only, no game/GPU/window tests, so no test lock):

- `build.bat` after the edits: two clean builds byte-identical to each other and
  to the phase 0 baseline, SHA-256 `670cdbd08d56d095f28db49b51fc23cc1a6cdb00f0261ce2e5ac7bc8ea9c47ea`
  = the released digest in `dinput8.dll.sha256` (untouched; CI workflow
  untouched). PE headers, imports (ntdll, KERNEL32, USER32, ADVAPI32, GDI32; no
  CRT), the 9 exports, the `DllMain@12` entry and the full disassembly are
  identical to baseline. reshade.cpp at `-std=c++23` compiles to a byte-identical
  object as at `-std=c++17` with this compiler.
- Mechanism test (scratch directory, synthetic modules, helpers extracted
  verbatim from the edited build.sh): exactly-one-source resolution (lone `.c`;
  lone `.cpp` from either name; both rejected; neither rejected); a `.cpp` with
  namespace/template/`static_assert` compiles under clang++ C++23; a `.c` using
  C++ keywords as identifiers compiles under clang in C mode; a mutation of a
  `.cpp` keeps the `.cpp` extension, compiles as C++ and links through a guarded
  header; two parallel mutations stay isolated in their own object directories.
- Compile+link of all 22 `t` lines and all 188 `broken` lines with the edited
  functions (run step stubbed, no game fixtures): every test and mutation
  compiles and links. The `script` ones (1 test + 9 mutations) need the external
  `../../../external/lua-5.1.5` checkout; the official SHA-verified Lua 5.1.5
  is now present outside the repository and all 10 compile and link on rerun,
  giving 22/22 tests, 188/188 mutations, 24/24 addon cases (compile+link only;
  catch verdicts are void without a game file). The sed/cmp guard still fails a
  mutation whose intended line is absent.
- Shared-header linkage probe: a C++23 TU including `base.h`, `gfx.h`, `panel.h`,
  `heap.h`, `addon.h`, `fgb_proto.h`, `fgb_motion_api.h`, `version.h`, a
  `.sites.h` and a `.bc.h`, referencing ~40 cross-boundary functions and data by
  address, links against the C objects with the actual DLL link command; imports
  unchanged (5 DLLs, no CRT).
- All five `tools/*_gen.c` shader generators reproduce the committed
  `src/*.bc.h` blobs exactly; `tests/loader_test.c` compiles and links;
  `sh -n build.sh` and Python syntax checks pass.

Blocked (no local `empire.retail.dll` fixtures on this machine; game binaries are
not downloaded): `sh build.sh` in any form stops at its fixture check, so the
full test suite on the three game builds, every mutation's behavioural catch,
the loader tests, the contract check and the late/normal starts are unverified;
`tools/sites.py --check` needs the game files at import, so the site
count/name/address/hash/length comparison to baseline could not be re-run. The
build.sh DLL path is covered by `build.bat`, which builds with the same commands.
All of this is CPU-only work; no test lock was needed.

**Coordinator verification (2026-12-20, follow-up to the above)** — the
coordinator independently reproduced the release digest via `build.bat` and via
the isolated production compilation/link block extracted verbatim from
`build.sh`, confirming both production build paths produce the released
SHA-256 `670cdbd08d56d095f28db49b51fc23cc1a6cdb00f0261ce2e5ac7bc8ea9c47ea`.
The official SHA-verified Lua 5.1.5 checkout is now present outside the
repository; on rerun via the scratch harness the 1 script test and all 9 script
mutations compile and link, bringing the totals to 22/22 tests, 188/188
mutations and 24/24 addon cases (compile+link only). Three build.sh defects
found during this rerun were fixed in a follow-up commit: `broken()` now uses
the generated copy path directly instead of resolving it through `src1` (a
stale copy with the previous extension no longer breaks incremental C→C++→C
mutation runs without cleaning; `src1` exactly-one checks still apply to real
sources and real duplicates still fail); the filtered `ONLY=` check propagates
`src1` errors explicitly before invoking Python (previously the error was
swallowed by command substitution and Python ran with an empty argument); and
the `addon_broken.py` invocation passes `CC`/`CXX` as native Windows paths via
`cygpath -m` (MSYS-style paths fail with Windows Python). Full shell run,
behavioural tests and site checks remain blocked by the missing game fixtures;
the tracker stays blocked.

### 2. Establish the 1:1 porting rules — reviewed pilot

Preserve function boundaries, names, data structures, control flow and resource
lifetimes. Limit edits to the extension change and fixes required for C++23
compilation, correct semantics and linkage. Explain any unavoidable deviations.
Defer RAII conversions, new abstractions, container changes and cleanup to phase 4.

- [x] Port `src/tilescan.cpp` first. Keep its algorithm and public interface intact.
      Address C++ diagnostics individually. Check lifetime, aliasing, narrowing,
      signed arithmetic and pointer conversions before introducing casts. The
      reviewed mechanical port does not by itself verify the phase.
- [ ] Run `ONLY=tilescan sh build.sh` in Git Bash with all three inputs. Confirm
      all five existing mutations are still detected. Build the production DLL,
      run the full suite and compare the binary interface to baseline. The full
      combined runtime suite remains pending.
- [x] Document the accepted diff pattern and any exceptions. The accepted pilot
      pattern uses guarded explicit `extern "C"` declarations at C and assembly
      boundaries, internal asm labels for symbol spelling, direct casts for C++
      conversions, constant-initialized fallback wrappers, and the
      `tests/helper_shim.cpp` C-linkage shim for the C addon test. Any new ABI,
      allocator or assembly design still requires separate review.

### 3. Complete the 1:1 port — one module at a time

Each name below is a separate task under `src/`. The grouping indicates review
needs. Inspect each module before assigning it. The pilot plus these 23 names
cover all 24 original C units.

| Area | Modules | Review focus |
|---|---|---|
| File and utility code | `strfix`, `attrcache`, `fileio`, `menuver`, `update` | Buffer sizes, encoding, handles, cache lifetime |
| Diagnostics and extensions | `diag`, `memwatch`, `plugins`, `script` | Callbacks, crash paths, plugin and Lua boundaries |
| Rendering and UI | `gfx`, `cull`, `uicache`, `panel`, `motion` | COM ownership, structure offsets, render state |
| Add-on integration | `helper`, `addon` | Shared protocol layout, test seam, ReShade interop |
| Engine-sensitive code | `soundguard`, `sort`, `round`, `frame`, `heap` | Assembly, concurrency, FPU state, allocator ownership |
| Common infrastructure last | `base`, `main` | All consumers, entry point, exports and initialization |

Use low-cost models for mechanical ports following the pilot, fixture inventory
and checklist verification. Give one worker ownership of shared build files and
mutation edits, or serialize those edits. Reserve ABI decisions, concurrency,
allocator changes and assembly review for an experienced reviewer. Keep a small
C boundary where it demonstrably reduces risk. Record why it remains.

**Before modernization**, account for all 24 ports and any documented C
exceptions. Run the full acceptance checks below, including in-game comparisons
against phase 0. Record the passing commit, build hashes and results as the
reference for phase 4. Repeated builds of the same revision should match.
The C and C++ revisions may produce different machine code.

### 4. Modernize the verified DLL — one design change per commit

Review each subsystem for concrete improvements. For each change, identify the
invariant it enforces and rerun the affected tests against the phase 3 reference.

- [ ] Introduce typed function bindings and non-owning engine views only for
      verified layouts. Assert `sizeof`, `alignof` and relevant `offsetof` values
      on standard-layout types. Record evidence and build applicability.
- [ ] Use namespaces, `constexpr`, `std::array`, `std::span` and local RAII where
      they clarify ownership or bounds. Check emitted dependencies and avoid
      wrapping game-owned memory in owning types.
- [ ] Consider `std::to_underlying` for scoped enums at ABI boundaries and
      `std::expected` for internal operations with distinct failure modes.
      Preserve existing error codes at C boundaries. With exceptions disabled,
      check the result before dereferencing and avoid throwing accessors.
- [ ] Separate engine interfaces from fixes. Consider `core/`, `engine/`,
      `fixes/`, `diagnostics/` and `graphics/` under `src/` only if navigation
      benefits justify upstream merge costs. Update discovery paths first.
- [ ] Verify the complete modernized DLL against the phase 3 reference using
      the same acceptance checks. Document deliberate low-level code retained
      for ABI, runtime or performance reasons.

## Current integrated status — `692c454`

All 24 original C translation units have been mechanically ported 1:1 to C++23,
independently reviewed and integrated at `692c454`; the pre-existing
`reshade.cpp` is also included. No original C module remains. These are
integration results, not phase verification.

- Both production build paths (`build.bat` and the `build.sh` DLL step) produced
  the same 484864-byte DLL, SHA-256
  `6ca71083d93eac84e5fa1b1e056845adaa5f7a2137d7f2c1f39750b5d4e7de71`.
  This is the unreleased fork digest, distinct from the upstream released C
  digest `670cdbd08d56d095f28db49b51fc23cc1a6cdb00f0261ce2e5ac7bc8ea9c47ea`
  in [dinput8.dll.sha256](../dinput8.dll.sha256). CI still checks the upstream
  digest and will reject the changed DLL; CI and the digest are unchanged.
- Steam validation verified 107 sites. PE inspection found entry `0x1EC0`
  `_DllMain@12`, the same 9 exports and the same 5 import DLLs (`ntdll.dll`,
  `KERNEL32.dll`, `USER32.dll`, `ADVAPI32.dll`, `GDI32.dll`), and no startup
  constructors.
- At `692c454`, all five Steam loader modes passed (mapped, ini, again, late,
  normal). The 2.4 contract checks passed in mapped/ini/normal modes: STATUS
  blocks matched, version marker 25, all five old exports retained, nine total.
- Steam development validation is complete, but the evidence comes from runs
  split across clean snapshots rather than a single uninterrupted full run:
  `aec14df` for 20 programs, `ec34e6b` for the addon, and `692c454` for the cull
  and final DLL. The same relevant source inputs as the final tree were
  verified. All 22/22 clean tests passed; all 188 `build.sh` broken invocations
  were caught (187 unique cases because `strfix` mutation 5 is repeated
  verbatim); all 24/24 addon mutations were caught. There were 212 executions
  covering 211 distinct cases. Logs were audited; some intentional broken
  variants were caught by exceptions rather than assertions.
- For a current Steam-only run, set `GAME=` to the Steam `empire.retail.dll`
  and `STEAMDIR=` to the Steam game folder. `STEAMDIR` supplies the private
  loader DLL copy and the default `data\data.pack`; `PACK=` overrides the pack.
- C++ addon: 24/24 caught. Mutation 19 is an intentional missing assembly
  argument case and causes an exception, which is the expected catch.
- C++ cull: clean test passed; 12/12 mutations caught.
- The accepted pilot pattern is explicit C linkage, internal asm labels, direct
  casts, constant-initialized fallback wrappers and the helper shim described
  in phase 2.
- The earlier `bd674ab` loader/contract results below are historical for that
  snapshot, not results for the 24-port integration. Strict beta/GOG release
  validation and the live campaign/battle comparison before modernization remain
  pending.

No phase completion is claimed beyond this evidence.

## Historical integration evidence — snapshot `bd674ab` (not current)

The earlier snapshot had twenty-two of the 24 original C modules reviewed and
assembled as integration candidates, enumerated from `src/*.cpp` excluding the
pre-existing `reshade.cpp`: `attrcache`, `base`, `diag`, `fileio`, `frame`,
`gfx`, `heap`, `helper`, `main`, `memwatch`, `menuver`, `motion`, `panel`,
`plugins`, `round`, `script`, `sort`, `soundguard`, `strfix`, `tilescan`,
`uicache` and `update`. Only `addon` and `cull` remained C at that snapshot.
Phase 3 was in progress; these were not verified phase completions.

- The baseline Steam panel's 39 mismatches are resolved by the test-only 240 Hz
  monitor fixture in `02463e9`, matching the original REF hashes. The C++ panel
  candidate passed 15/15 mutations. The cleaned `strfix` passed 8/8; fixed
  `attrcache` passed 6/6, including the seven-thread check with zero differences.
- Synthetic helper mutation 15 is resolved by `13a1886`; the C++ helper passed
  20/20 mutations. The C addon test passed with the C++ shim
  (`tests/helper_shim.cpp`).
- The integrated CPU batch (`frame`, `menuver`, `plugins`, `script`, `diag`,
  `memwatch`, `update`) passed 43/43 mutations. These module tests come from
  separate revisions, NOT a full final suite.
- At `bd674ab`, both `build.bat` and `build.sh` produced the combined DLL
  SHA-256 `b9c8e4b8dcf5080eb04c93d4a561cc0e67ee75c81d90d70b8edae238594c137f`
  (482816 bytes); 107 Steam sites matched, all five loader modes passed, and all
  three 2.4 contract checks passed (version marker 25, all five old exports
  present, nine total). PE: `DllMain@12` entry `0x1EC0`, the same five import
  libraries (`ntdll.dll`, `KERNEL32.dll`, `USER32.dll`, `ADVAPI32.dll` and
  `GDI32.dll`), no startup constructors. The release digest was not edited.
- Three-build release validation, the full final suite and live-game checks
  remain outstanding.

No phase completion is claimed beyond this evidence.

## Reusable worker brief for the 1:1 port

> Port **one named module** following the reviewed pilot. Own its source and
> explicitly assigned tests only. Report required shared edits to the build
> owner. Apply only the C++23 compatibility changes described in phase 2.
> Preserve semantics and ABI. Do not modernize, tune, reformat unrelated code,
> weaken tests or change release hashes. Stop and report any uncertain ownership,
> layout, calling convention or synchronization decision. Return the diff summary,
> commands run, results per build, mutation counts and outstanding risks.

## Acceptance and rollback

For each port, identify all consuming tests from the `t` lines in `build.sh`.
Use their test names with `ONLY`. Check the expected tests actually ran.
`QUICK=1` skips mutations and is useful only for iteration. Before integration,
run the full suite, compare both production build paths, inspect PE imports
and exports, and explain any checksum changes. A missing fixture leaves that
check unverified. Keep the last passing commit available for rollback.

Before release, smoke-test DLL loading, a campaign and a large battle. Compare
frame times and replay behaviour to the unchanged mod under the same conditions.
Investigate regressions by reverting or bisecting individual ports. Track
performance gains separately from migration acceptance.
