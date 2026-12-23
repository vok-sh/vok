# Vok contributor guide

Engineering rules for people and coding agents in this repository (`CLAUDE.md` links here). Read only the documents your change needs.

## Principles

- **Know why and subtract first.** Remove or reuse before adding; the same value with less code wins. No speculative features, defensive layers, fallbacks, or compatibility paths for our own on-disk/wire formats before 1.0 (replace the old version and delete its reader, migration, and samples). Compatibility with external formats and protocols stays.
- **First principles.** Design from developer needs and physical limits, not inherited habits; keep an inherited mechanism only when measurements prove it best.
- **One owner, one path, fix the class once.** Extend the owning module; never add a parallel path or a local helper copy (search first). A change that adds a path removes the old one in the same commit. Find every site of a defect class, unify to one owner, and fix there — never patch one copy or add retries/guards beside the owner.
- **One design system.** Screens are `.vhtml` templates of `app/components/` and `app/theme/`. Product CSS holds layout only (no copied parts, raw colors/sizes, or inline styles). Add missing parts to VokApp.
- **No dead code or sleep loops.** Delete unused code, docs, tests, and repetitions. Wait on the owner's `Task.Cell`, never a sleep loop.
- **Smallest check; smoke until the end.** Verify with the cheapest check that answers the question (touched tests, small input, short profile). Run full benchmarks once after the last improvement (report best of 3). Never relax checks to pass; when fixes repeat without root cause, improve visibility or fix the class.
- **Our profiler and debugger first.** Measure time, memory, GPU, or I/O with `vok profile` (including `gpu`/`llm` plugins, [AI-PROFILING](docs/internals/ai-profiling.md)) and diagnose faults with `vok debug`. Never write throwaway timing/parsing scripts, print timers, or use external profilers (`perf`, `py-spy`, `nsys`, `nvidia-smi` loops) for what our tools show or could show — add missing views to `tools/perf` with tests first. Cite the profile session or benchmark for performance claims. Write new repo tools in Vok (keep pre-compiler bootstrap/installer scripts portable; use host language only when integration fixtures require it).

## Code and writing rules

- Code, comments, commit messages, and docs are strictly English in short, plain sentences (never Korean except explicit unicode/locale test fixtures). Docs under `docs/` state what is true today.
- Fallible functions declare `T throws E` and `throw`; never return `Result.ok`/`Result.err` (exception: compiler workspace, [COMPILER](docs/internals/compiler.md#workspace-and-limits)).
- Leave a one-line comment at easily misread code explaining intent and what breaks if changed. Copy bytes with `Stream.copyTo`; SigV4 lives only in `vok/crypto`.
- Behavior changes include regression tests ([tests/README](tests/README.md)). Commit sources, tests, expected outputs, and docs only (`bench/results/*/*.json` via `record` is a source; test corpora live in `tests/data.lock`; builds/caches stay out of git).

## Where to read

| When working on | Read |
| --- | --- |
| Writing Vok (differences from TypeScript) | [TYPESCRIPT](docs/reference/typescript.md), [LANGUAGE](docs/reference/language.md) |
| Compiler, bootstrap, goldens | [COMPILER](docs/internals/compiler.md), [bootstrap/README](bootstrap/README.md) |
| Runtime, memory, tasks, system, macOS | [RUNTIME](docs/internals/runtime.md), [MEMORY](docs/internals/memory.md), [SYSTEM](docs/internals/system.md), [MACOS](docs/internals/macos.md) |
| CLI, tools, debugging, performance | [TOOLS](docs/internals/tools.md), [DEBUGGING](docs/guides/debugging.md), [PERFORMANCE](docs/guides/performance.md), [BENCHMARKS](docs/operations/benchmarks.md) |
| Markup (`.vhtml`) and VokApp | [VHTML](docs/reference/vhtml.md), [APP-ARCHITECTURE](docs/internals/app.md), [app/README](app/README.md) |

## Commands and repository checks

```sh
bin/vok bootstrap              # build compiler from seed (after compiler/ edits)
bin/vok check FILE.vok         # type-check FILE.vok
bin/vok test FILE.test.vok     # run one test file (or `bin/vok test NAME` for tests/NAME)
bin/vok FILE.vok ARG...        # run a Vok script
bin/vok fmt FILE.vok           # format FILE (--check reports without editing)
bin/vok profile run -- CMD     # profile CMD; then explain, phases, critical-path, top, compare
bin/vok debug FILE.vok ARG...  # stop at a fault or breakpoint with values
bin/vok structure              # verify package imports, concepts, duplicates, test data (0 violations)
```

- Follow [CONTRIBUTING.md](CONTRIBUTING.md) for prerequisites, DCO (`git commit -s`), SPDX headers (`Apache-2.0` / `REUSE.toml`), and PR scope (≤72 char subject, one cohesive change).
- Keep `bin/vok structure` at 0 violations (`structure/packages` declares `public`, `mirrors`, `sources`; helpers shared by `tests/` and `bench/` live in `tools/`).
- For an A/B of one change, build only the release program (`build --release`, with `--warmup` for DB kernels; [PERFORMANCE](docs/guides/performance.md#a-release-build-for-an-ab)); clang time uses `clang -ftime-report` on `build/module-parts.*`.
- A new SDK module is registered in `sdk/package.json` (no compiler change needed). Commit a new seed (`bootstrap/compiler.ll.xz`) only when the committed seed can no longer bootstrap.
