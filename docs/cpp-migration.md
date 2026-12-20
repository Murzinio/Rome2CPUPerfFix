# Incremental C++23 migration

**Goal** — Use modern C++ to make ownership, bounds and engine interfaces
explicit in the 32-bit DLL. Preserve behaviour, binary interfaces and upstream
mergeability. Measure performance work separately using the
[battle performance plan](battle-performance.md).

First validate the C++23 build and tests. Then port the entire DLL 1:1, one
module at a time. Start modernization only after verifying the complete port.
This gives us a clean baseline for isolating language and ABI regressions
from later design changes.

At `e2ff32d`, the DLL has 24 C translation units and one C++17 unit
(`reshade.cpp`), about 8,200 implementation lines in total. Of 30 headers,
17 are generated site tables and five contain shader bytecode. Keep tests in C
where practical. Leave the mod manager, vendored code and shader generators
alone. Change build and test tooling only as needed for mixed-language support.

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

- [x] Record commit, compiler version, environment, DLL hash, PE architecture,
      entry point, exports, imports and test results. Build twice from clean
      outputs with [build.bat](../build.bat) and compare hashes.
- [ ] Run [build.sh](../build.sh) with the three local `empire.retail.dll`
      inputs (`GAME`, `BETA`, `GOG`). Check the compiler path, Python dependencies
      and external test fixtures first. Record unavailable checks and pre-existing
      failures. Keep game binaries and local paths out of commits.
      **Blocked 2026-12-20: no local `empire.retail.dll` fixtures on the build
      machine** (searched the usual `gamebins` locations and the Steam folder;
      none present, and game binaries are not downloaded). `sh build.sh` stops at
      "the three empire.retail.dll files are needed" and `tools/sites.py --check`
      at the missing file, so every fixture-dependent check (fix tests on the
      three builds, broken-copy runs, loader tests, the contract check, late /
      normal starts) is unverified here.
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

### 1. Establish mixed C and C++23 builds — one owner for shared files

- [ ] Teach both build scripts to resolve each module to exactly one source.
      Build separate objects with clang for C and clang++ in C++23 mode for C++, including
      test dependencies. Keep the existing DLL link step. Use unique object
      paths per test and mutation because the shell script runs tests in parallel.
- [ ] Update [sites.py](../tools/sites.py) and the shell script's filtered
      checks to discover both extensions and derive the same header names.
      Compare site counts, names, addresses, hashes and lengths to baseline.
- [ ] Preserve the source language of each deliberately broken copy. A mutation
      must change the intended line, compile, run and fail its behavioural check.
      A failed compilation does not count as a caught mutation.
- [ ] Make shared headers usable from both languages. Account for the existing
      ReShade C declarations and the direct inclusion of `helper.c` by
      [addon_test.c](../tests/addon_test.c). Plan a C-compatible test seam
      before moving that source to C++.
- [ ] Keep all 24 C modules unchanged. Compile the existing ReShade unit in
      C++23 mode with the pinned compiler. Verify both production build paths,
      the full test suite and the DLL's runtime dependencies before the pilot.
      Check individual library features against the actual DLL link as needed.

### 2. Establish the 1:1 porting rules — reviewed pilot

Preserve function boundaries, names, data structures, control flow and resource
lifetimes. Limit edits to the extension change and fixes required for C++23
compilation, correct semantics and linkage. Explain any unavoidable deviations.
Defer RAII conversions, new abstractions, container changes and cleanup to phase 4.

- [ ] Try `src/tilescan.c` first. Keep its algorithm and public interface intact.
      Address C++ diagnostics individually. Check lifetime, aliasing, narrowing,
      signed arithmetic and pointer conversions before introducing casts.
- [ ] Run `ONLY=tilescan sh build.sh` in Git Bash with all three inputs. Confirm
      all five existing mutations are still detected. Build the production DLL,
      run the full suite and compare the binary interface to baseline.
- [ ] Document the accepted diff pattern and any exceptions. If the pilot needs
      a new ABI, allocator or assembly design, resolve that separately before
      handing out repetitive work.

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
