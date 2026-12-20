# Rome II battle performance plan

**First milestone:** reproduce a slow large battle, account for the game thread's
time, and identify one expensive operation with a testable correctness contract.
Measure improvements against the unmodified performance mod as well as vanilla.

## What we know

At fork point `97b336c`, the [existing fixes](../README.md) include radix sorting,
parallel soldier draw-list sorting, tile feedback scanning, faster x87 conversions,
unit card caching, distance culling, an optional allocator and loading improvements.
Parallel draw-list sorting establishes a precedent for independent batches.
It tells us little about dependencies between soldiers during a simulation tick.

The [upstream measurements](../Rome2CPUPerfFix_README.txt) report 118.4 to
140.4 average FPS in one large battle with the v1.0 fixes (+19%). A separate
Divide et Impera loading test went from 38 to 20 seconds between v1.0 and v1.1.
These results have not been independently reproduced here. The current fork
includes later changes, and its remaining bottlenecks are unknown.

## Establish the critical path

1. Pick a repeatable replay with a dense melee. Record the game build, mod
   revision, hardware, settings, unit count, camera, simulation speed and time
   window. Include an approach phase and a quieter control. Verify that repeated
   runs reach the same battle state before comparing timings.
2. Compare vanilla, the unchanged mod and the mod with one experimental change.
   Warm up first, alternate conditions and repeat each several times. Disable
   frame generation, VSync and frame caps. Check GPU headroom by reducing
   resolution. Keep culling and other quality settings consistent between mod runs.
3. Use the same external capture tool (e.g. CapFrameX) across all runs. Report
   median and p99 frame times in ms and run-to-run spread. For mod runs,
   [frame.c](../src/frame.c) also writes per-second summaries to `fps_log.csv`
   when `fps_on.txt` exists at startup. Remove the flag to finish the capture.
4. Sample CPU stacks with VTune or AMD uProf. Use ETW and Windows Performance
   Analyzer to distinguish running, ready and blocked time. Separate simulation,
   render preparation, UI and waits. For a long wait, follow the worker or GPU
   dependency that releases it. Avoid adding overlapping worker times to frame time.
5. Add narrow timing probes or Tracy zones where samples leave ambiguity. Measure
   calls per tick, cost per call and ticks per frame. Check instrumentation
   overhead with probes disabled. Upstream's private timing probes are absent.

**Decision point:** choose the largest reproducible source of recoverable
milliseconds. If the thread mostly waits at a barrier, inspect the last job to
finish before optimizing the waiting code. If camera distance changes cost at
the same simulation tick, investigate visibility, animation and draw preparation.

## Candidate experiments

These are hypotheses to test against profiles. Start with the smallest change
that preserves observable behaviour.

| Candidate | First experiment | Main risk |
|---|---|---|
| Neighbours, collision avoidance and spatial queries | Count candidates, repeated searches and distance tests per soldier as density rises | Missing candidates or changing tie order |
| Formation targets and terrain height | Count identical queries within a tick and identify invalidation points before caching | Stale results after movement or terrain changes |
| Stationary units | Measure repeated work while idle and identify events that invalidate it | Missing orders, threats or combat transitions |
| Allocation and memory locality | Trace temporary allocations and cache misses. Try reusable scratch space or contiguous hot fields, including gather and scatter costs | Object lifetime, aliasing and copying overhead |
| Vector math | Benchmark SIMD on a pure, high-volume loop against original outputs | x87 precision, rounding and branch thresholds |
| Animation and render preparation | Compare close and distant views, then isolate repeated visible-set or pose work | Gameplay dependencies on animation events |
| Job scheduling | Plot dispatch, worker completion and barriers. Try independent batches within an existing phase | Load imbalance, contention and hidden shared writes |

For example, velocity calculation could run in parallel **if** every soldier
reads the same immutable snapshot and writes only its own result. Apply movement
and combat in the original order. First check whether later soldiers currently
observe earlier movement within the same tick. If they do, snapshotting changes
the algorithm even with one worker. Also check RNG, callbacks, allocators and
shared scratch buffers. Defer broad combat parallelization and simulation/render
decoupling until isolated changes have been measured.

## Reverse engineering and validation

1. Map sampled module-relative addresses into IDA/Hex-Rays or Ghidra for the
   exact game build. Start from known sites in [the source](../src/) and the
   [site generator](../tools/sites.py). Follow only the relevant callers and data.
2. Use AI through REA or an MCP integration to propose names, types, ownership,
   side effects and test cases. Record evidence and uncertainty. Verify calling
   conventions, field offsets, lifetimes and writes against assembly and traces.
3. Implement a switchable replacement following the existing C DLL conventions.
   A standalone C++ harness can help prototype algorithms. Retain the repository's
   per-build byte checks and skip unknown code. Keep game binaries out of Git.
4. Follow [the existing tests](../tests/) to compare original and replacement
   code on equivalent isolated inputs. Check output order, mutated memory, RNG
   progression and floating-point state. Include empty, dense and boundary cases.
   Confirm that the test catches a deliberately broken implementation.
5. Establish vanilla replay repeatability. Where accessible, compare simulation
   state at fixed ticks and locate the first divergence. Repeat with different
   worker counts. Verify multiplayer separately before claiming compatibility.
6. Re-run the benchmark without profiling overhead. Record regressions and keep
   the change only if the gain exceeds noise and correctness checks pass.

## Scope and expectations

Estimate upside from critical-path time. If a function takes 40% of frame time
and becomes four times faster, a 20 ms frame becomes 14 ms, about 43% more FPS
assuming no new bottleneck. This example is illustrative. Gains from different
fixes can overlap.

Initial planning estimates for one experienced engine programmer with AI support
are 1–2 days for tooling and a benchmark, 2–5 days for initial mapping, 2–7 days
for a first measurable change and 2–6 weeks for several validated fixes. Substantial
simulation parallelization could take 1–4 months or longer. These estimates overlap
and depend on what the first profile reveals. A 25–40% total uplift over vanilla
is a stretch goal to reassess after profiling. There is no measured estimate yet
for incremental gains over the existing mod.

## Architecture questions to resolve

Use public evidence and non-confidential recollections as leads. Verify each
answer against the Rome II build under test.

- Which Warscape generation do the recollections describe? Which later changes
  addressed bottlenecks that may still exist in Rome II?
- How are responsibilities split between units, formations and soldiers?
- Which phases already dispatch jobs, and where must workers synchronize?
- Which systems dominated large-battle profiles? Do named profiling scopes or
  markers survive in the retail build?
- How do simulation ticks, replay inputs, multiplayer synchronization, RNG,
  numeric precision and entity iteration order interact?
