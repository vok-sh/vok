---
description: "Vok in the LangArena benchmark: 50 programs against Cypra, Goose, C and Rust, with the losses, the exact flags and the steps to repeat it."
---
# LangArena (50 Programs): Vok vs C, Rust and Goose

**Who wrote this and where others win:** I build Vok, so take our own runs with salt. In our newest run with LangArena's own script (2027-01-02, Vok 0.6.9), **Vok is fastest in total (28.63 s against 32.61 s for [Cypra](https://github.com/6bjjjj/cypra) and 39.23 s for Goose), geometric mean (0.438 s), and average peak memory (21.71 MB)**, while Goose (18) and Cypra (16) win more single programs than Vok (8). We submitted it as [pull request 49](https://github.com/kostya/LangArena/pull/49); the owner's own measurement decides.

Vok is one general Apache-2.0 engine in a single binary without Python, written in its own language with its own compiler, running local LLMs and 25+ multimodal model families across NVIDIA CUDA, AMD ROCm/HIP, and Apple Metal.

---

## The official script, with Cypra (2027-01-02, Vok 0.6.9)

`PROD=1 ruby benchmarks.rb` of LangArena on an AMD Ryzen 9 5900X, every language in its own container pinned to the same 6 physical cores / 12 threads, one run. All 50 checksums pass for all five.

| Language | Total (s) | Geomean (s) | Average memory (MB) | Single-test wins (/ 50) |
| --- | ---: | ---: | ---: | ---: |
| **Vok 0.6.9** (`1ad7ec7`) | **28.63** | **0.438** | **21.71** | 8 |
| Cypra 0.2.2 (gcc 16.0.1) | 32.61 | 0.444 | 46.56 | 16 |
| Goose v2026.6 (clang 23.1.6) | 39.23 | 0.537 | 25.27 | **18** |
| C (clang 23.1.6) | 50.82 | 0.765 | 22.57 | 6 |
| Rust 1.101.0 | 51.74 | 0.786 | 29.02 | 4 |

*(Win counts include exact ties across the five languages.)*

Cypra's compiler recognizes the four Matmul programs and CRC32 and replaces them with SIMD kernels. Without those five programs the totals are Vok 26.49 s, Goose 31.22 s, Cypra 31.77 s, C 42.87 s, Rust 43.22 s. Compared with our earlier Vok 0.6.8 run (`41.36 s` total, `0.615 s` geomean, `33.8 MB` average memory), Vok 0.6.9 cut total runtime by 30.8% and average memory by 35.8%.

In a 5-round interleaved confirmation on the same 6 cores (`Vok 0.6.9` vs `Cypra 0.2.2`, 50/50 checksums in all rounds), Vok won all 5 rounds on total time (`28.24 s` vs `31.64 s` median, `-10.7%`; `26.07 s` vs `30.80 s` excluding the five kernels) at less than half the memory (`21.53 MB` vs `47.75 MB` average peak RSS, lower on 49/50 tests), while median geometric mean was essentially tied (`0.432 s` vs `0.430 s`, within 0.5%).

Worst losses of Vok 0.6.9 outside those five kernels: `Compress::LZWDecode` 2.65× (Goose), `Etc::CacheSimulation` 2.43× (Cypra), `Sort::Self` 2.14× (Cypra), `Json::ParseDom` 2.12× (C), `Etc::Words` 2.00× (Cypra).

To repeat it: check out the branch of [pull request 49](https://github.com/kostya/LangArena/pull/49), build the images with `sh build-docker.sh` (all languages need more than 35 GB of disk), and run `PROD=1 ruby benchmarks.rb`. Cypra comes from [pull request 45](https://github.com/kostya/LangArena/pull/45).

## Our earlier run, five rounds, without Cypra (2027-01-01)

Measured on **2027-01-01** on an **AMD Ryzen 9 5900X 12-Core Processor (24 threads), 31 GB RAM, Linux 7.0**, 5 interleaved rounds, median per program. Vok was measured on commit `fd4e32e5ff` (version `0.6.7`; the current release is `0.6.9`, which this table does not measure). Note: the 18.67 MiB mean peak RSS in this earlier run used inline Maze neighbors rather than the reference's `Vec` neighbor list.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../images/langarena-dark.svg">
  <img alt="LangArena 50 programs sum of medians in seconds: Vok 33.81s, Goose 36.89s, Rust-max 44.90s, C 46.30s, Rust 46.87s, C-max 46.99s" src="../images/langarena-light.svg">
</picture>

| Build | Compiler & flags | Sum (s) | Geomean (s) | Mean peak RSS (MiB) | Single-test wins (/ 50) |
| --- | --- | ---: | ---: | ---: | ---: |
| **Vok** | `vok 0.6.7` (`fd4e32e5ff`), `--release` (x86-64 + runtime AVX2/AVX-512 dispatch) | **33.81** | **0.497** | **18.67** | 11 |
| **Goose** | `goose v2026.6` (`-O2 --standalone`) + `clang 23.1.8 -O2 -w` | 36.89 | 0.504 | 24.99 | **15** |
| **Rust-max** | `rustc 1.101.0`, `-O3`, fat LTO, 1 CGU, `panic=abort`, `target-cpu=native` | 44.90 | 0.684 | 28.36 | 4 |
| **C (prod)** | `clang 23.1.8`, `-O2 -DNDEBUG -fstack-protector-strong -fno-omit-frame-pointer` | 46.30 | 0.704 | 22.27 | 4 |
| **Rust (prod)** | `rustc 1.101.0`, `cargo build --release` (16 CGUs, no LTO, baseline x86-64) | 46.87 | 0.717 | 28.63 | 1 |
| **C-max** | `clang 23.1.8`, `-O3 -march=native`, full LTO | 46.99 | 0.695 | 22.36 | **13** |

*Win rule:* Strict sole wins across all 6 builds (exact ties excluded, matching VokBench): Goose 15, C-max 13, Vok 11, C (prod) 4, Rust-max 4, Rust (prod) 1, plus 2 exact ties (`hash-crc32`: C and Rust at `{{bench.compiler-langarena.hash-crc32.c}}`; `maze-bfs`: Goose and C-max at `{{bench.compiler-langarena.maze-bfs.goose}}`; `48 + 2 = 50`). (On the 4-build default-flags slice on VokBench, Vok has 12 sole wins.)

Worst five losses for Vok in that published 6-build run (by ratio against the fastest of the six builds):

- `json-parsedom`: Vok `{{bench.compiler-langarena.json-parsedom.vok}}` vs `C-max` `{{bench.compiler-langarena.json-parsedom.c-max}}` (`2.54×` slower)
- `compress-lzwdecode`: Vok `{{bench.compiler-langarena.compress-lzwdecode.vok}}` vs `Goose` `{{bench.compiler-langarena.compress-lzwdecode.goose}}` (`2.50×` slower)
- `calculator-ast`: Vok `{{bench.compiler-langarena.calculator-ast.vok}}` vs `Goose` `{{bench.compiler-langarena.calculator-ast.goose}}` (`1.67×` slower)
- `binarytrees-arena`: Vok `{{bench.compiler-langarena.binarytrees-arena.vok}}` vs `Goose` `{{bench.compiler-langarena.binarytrees-arena.goose}}` (`1.53×` slower)
- `etc-cachesimulation`: Vok `{{bench.compiler-langarena.etc-cachesimulation.vok}}` vs `C-max` `{{bench.compiler-langarena.etc-cachesimulation.c-max}}` (`1.45×` slower)

Raw 5-round data and per-program tables: [`bench/results/compiler/langarena.json`](https://github.com/vok-sh/vok/blob/main/bench/results/compiler/langarena.json), [`bench/comparisons/langarena.json`](https://github.com/vok-sh/vok/blob/main/bench/comparisons/langarena.json), and [VokBench](https://bench.vok.sh/languages/langarena).

---

## Use it yourself in three commands

From a clean Linux or macOS machine (no Python or Node required):

```sh
# 1. Install Vok
curl -fsSL https://vok.sh/install | sh

# 2. Write a small program
printf 'const xs = [3, 1, 4, 1, 5];\nconsole.log(xs.length);\n' > hello.vok

# 3. Compile and run natively
vok run --fast hello.vok
```

---

## Repeat the measurement

- **Expected time & cost:** ~15–25 minutes for 5 interleaved rounds of all 50 programs across 6 builds; \$0 on your own Linux x86-64 machine.
- **Observed variance:** Across our 5 undisturbed rounds, total time varied by `2.1%` for Vok (`0.4%` Rust, `1.0%` Rust-max, `1.6%` C, `1.8%` C-max, up to `9.5%` Goose). Median per-program spread was `1.2%`.
- **Exact toolchains:**
  - Vok: `vok 0.6.7` (`fd4e32e5ff`, built with `--release`)
  - Rust: `rustup toolchain install 1.101.0 --profile minimal` (`cargo build --release`, and `-O3` + fat LTO + 1 CGU + `panic=abort` + `target-cpu=native`)
  - C: `LLVM-23.1.8-Linux-X64.tar.xz` (`make prod`: `-O2 -DNDEBUG -fstack-protector-strong -fno-omit-frame-pointer -Wl,-z,relro,-z,now -Wl,--gc-sections`; and `C-max`: `-O3 -march=native` + full LTO)
  - Goose: `v2026.6` (`goose -O2 --standalone`, compiled with `clang 23.1.8 -O2 -w`)

```sh
# In a checkout of this repository.
# 1. Clone LangArena and build the suite's reference binaries (prod + max)
git clone https://github.com/kostya/LangArena

# 2. Build the Vok LangArena harness
vok build --release bench/compiler/langarena/main.vok -o /tmp/langarena

# 3. Run 5 interleaved rounds across all builds
export LANGARENA_CONFIG=LangArena/run.js
export LANGARENA_PROGRAMS="vok=/tmp/langarena rust=RUST rust-max=RUST_MAX c=C c-max=C_MAX goose=GOOSE"
bin/vok bench run compiler/langarena
```

See [`bench/compiler/langarena/README.md`](https://github.com/vok-sh/vok/blob/main/bench/compiler/langarena/README.md) for the exact `rounds.vok` recording commands and `score.vok` notes.

---

## Why it is fast

1. **Copy-on-write value semantics and low-overhead memory layout:** Vok compiles TypeScript-syntax `.vok` files directly through LLVM ([`compiler/`](https://github.com/vok-sh/vok/tree/main/compiler)) with value-oriented arrays, strings, and slab-friendly allocation ([`runtime/`](https://github.com/vok-sh/vok/tree/main/runtime)), keeping average peak RSS at `21.71 MB` across the 50 programs in the 0.6.9 official run (vs `22.57 MB` C, `25.27 MB` Goose, `29.02 MB` Rust, `46.56 MB` Cypra).
2. **Runtime SIMD dispatch:** Vok binaries target portable x86-64 while dispatching AVX2/AVX-512 paths automatically at runtime, which helps numeric and hashing kernels without requiring separate host-only binaries.
3. **2D register-tiled matrix loops without `-fast-math`:** For general counted 3-level `f64` bilinear reduction nests ([`compiler/llvm_outer_simd_2d.vok`](https://github.com/vok-sh/vok/blob/main/compiler/llvm_outer_simd_2d.vok)), the compiler packs an 8-wide strip of `B` columns in L1 cache and computes a `6×8` block in 12 `<4 x double>` registers (`MC = 120`, `KC = 128`). It emits separate unflagged `fmul` and `fadd`/`fsub` instructions in exact left-to-right `k` order — no `-fast-math`, no FMA, and no reordering of additions — so results are bit-identical to scalar IEEE-754 execution while keeping bounds and copy-on-write checks intact. The rule is structural rather than benchmark-specific: it matches transposed (`B[j][k]`) and non-transposed (`B[k][j]`) layouts, hoisted `aRow = A[i]` / `bCol = B[j]` bindings, commuted `B * A`, `+` or `-` accumulation, up to two immutable `f64` temporaries in the inner loop, arbitrary `(i0..i1, j0..j1, k0..k1)` bounds, fresh-row `C.push(cRow)` or in-place `C[i][j]` updates (with an invariant initializer or loaded `C[i][j]`), and rejects non-associative forms like `C[i][j] += s` that would alter rounding.
4. **Why C is slower in the sum (`{{bench.compiler-langarena.seconds.c}}` vs `{{bench.compiler-langarena.seconds.vok}}` in the 5-round run):** Ten tests account for most of the gap — led by `binarytrees-obj`, `graph-astar`, `csv-parse`, `sort-self`, and `etc-words`. Much of this reflects per-node `malloc`/`free`, `qsort` callback overhead, and hash-table implementations in the suite's C ports (Goose beats C by similar margins on those same tests).

---

## Which GPUs, systems, and models work

LangArena runs on CPU only. For supported operating systems, GPUs (NVIDIA CUDA, AMD ROCm/HIP, Apple Metal), and native model families, see [Hardware and devices](./hardware.md) and [`README.md`](https://github.com/vok-sh/vok/blob/main/README.md).

---

## Limits and known faults

- **Our own run, not the official LangArena board:** We wrote the 50 Vok ports ([`bench/compiler/langarena/`](https://github.com/vok-sh/vok/tree/main/bench/compiler/langarena)). An expert could speed up individual ports in every language.
- **Linked-object parity:** `game_of_life.vok`, `maze.vok`, `neural_net.vok`, and `binarytrees.vok` allocate linked objects to match the LangArena reference.
- **Library-dominated rows:** JSON, Base64, CSV, and regex rows measure libraries as much as compilers.
- **Threading & scale:** `matmul-t16` runs 16 threads on a 12-core (24-thread) CPU. Small benchmark programs do not measure compile time, multi-day memory behavior, or large-codebase scaling.

---

## Report a different result

If you get different numbers on your hardware, find a non-equivalent port, or hit a compiler bug, [open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with your CPU model, OS, compiler versions, and the raw `rounds.vok` output.
