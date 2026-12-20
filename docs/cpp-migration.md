# Incremental C++20 migration

**Goal** — Make the 32-bit DLL easier to extend and verify while preserving its
behaviour, binary interfaces and upstream mergeability. Measure performance work
separately using the [battle performance plan](battle-performance.md).

At `e2ff32d`, the DLL has 24 C translation units and one C++17 unit
(`reshade.cpp`), about 8,200 implementation lines in total. Of 30 headers,
17 are generated site tables and five contain shader bytecode. Keep tests in C
where practical. Leave the mod manager, vendored code and shader generators
alone. Change build and test tooling only as needed for mixed-language support.

## Invariants for every change

- Keep the i686 llvm-mingw target, optimization and warning settings, custom
  DLL entry point, export definitions and `-nostdlib` link. Use C++20 with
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

### 0. Record the baseline — build owner

- [ ] Record commit, compiler version, environment, DLL hash, PE architecture,
      entry point, exports, imports and test results. Build twice from clean
      outputs with [build.bat](../build.bat) and compare hashes.
- [ ] Run [build.sh](../build.sh) with the three local `empire.retail.dll`
      inputs (`GAME`, `BETA`, `GOG`). Check the compiler path, Python dependencies
      and external test fixtures first. Record unavailable checks and pre-existing
      failures. Keep game binaries and local paths out of commits.
- [ ] Resolve the fork's checksum policy before accepting a changed DLL.
      [CI](../.github/workflows/build.yml) compares against the upstream release
      digest. Preserve that reference separately if adopting a fork digest.
      Require reproducible builds and review before updating any expected hash.

### 1. Make the build bilingual — one owner for shared files

- [ ] Teach both build scripts to resolve each module to exactly one source.
      Compile C with clang and C++ with clang++ into separate objects, including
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
- [ ] Verify the unchanged C modules first. Exercise C++20 on the existing
      ReShade unit separately and check the DLL for new runtime dependencies.

### 2. Establish one reference conversion — reviewed pilot

- [ ] Try `src/tilescan.c` first. Keep its algorithm and public interface intact.
      Address C++ diagnostics individually. Check lifetime, aliasing, narrowing,
      signed arithmetic and pointer conversions before introducing casts.
- [ ] Run `ONLY=tilescan sh build.sh` in Git Bash with all three inputs. Confirm
      all five existing mutations are still detected. Build the production DLL,
      run the full suite and compare the binary interface to baseline.
- [ ] Document the accepted diff pattern and any exceptions. If the pilot needs
      a new ABI, allocator or assembly design, resolve that separately before
      handing out repetitive work.

### 3. Port the remaining modules — one row at a time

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

### 4. Refactor after equivalence — separate proposals

- [ ] Introduce typed function bindings and non-owning engine views only for
      verified layouts. Assert `sizeof`, `alignof` and relevant `offsetof` values
      on standard-layout types. Record evidence and build applicability.
- [ ] Use namespaces, `constexpr`, `std::array`, `std::span` and local RAII where
      they clarify ownership or bounds. Check emitted dependencies and avoid
      wrapping game-owned memory in owning types.
- [ ] Separate engine interfaces from fixes. Consider `core/`, `engine/`,
      `fixes/`, `diagnostics/` and `graphics/` under `src/` only if navigation
      benefits justify upstream merge costs. Update discovery paths first.

## Reusable worker brief

> Port **one named module** following the reviewed pilot. Own its source and
> explicitly assigned tests only. Report required shared edits to the build
> owner. Preserve semantics and ABI. Do not tune, reformat unrelated code,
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
