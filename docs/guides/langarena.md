---
description: "Vok in the LangArena benchmark: 50 programs against Cypra, Goose, C and Rust, with the losses, the exact flags and the steps to repeat it."
---
# LangArena (50 Programs): Vok vs C, Rust and Goose

**Who wrote this and where others win:** I build Vok, so take our own runs with salt. In our newest run with LangArena's own script (2027-01-02, Vok 0.6.8), **[Cypra](https://github.com/6bjjjj/cypra) is the fastest in total, 35.20 s against 41.36 s for Vok**, and Goose (17), Cypra (14) and C (8) win more single programs than Vok (7). Vok is second by total time and third by geometric mean. We submitted it as [pull request 49](https://github.com/kostya/LangArena/pull/49); the owner's own measurement decides.

Vok is one general Apache-2.0 engine in a single binary without Python, written in its own language with its own compiler, running local LLMs and 25+ multimodal model families across NVIDIA CUDA, AMD ROCm/HIP, and Apple Metal.

---

## The official script, with Cypra (2027-01-02)

`PROD=1 ruby benchmarks.rb` of LangArena on an AMD Ryzen 9 5900X, every language in its own container pinned to the same 6 cores, one run. All 50 checksums pass for all five.

| Language | Total (s) | Geomean (s) | Average memory (MB) | Single-test wins (/ 50) |
| --- | ---: | ---: | ---: | ---: |
| Cypra 0.2.2 (gcc 16.0.1) | **35.20** | **0.484** | 44.8 | 14 |
| Vok 0.6.8 | 41.36 | 0.615 | 33.8 | 7 |
| Goose v2026.6 (clang 23.1.6) | 42.72 | 0.584 | 25.3 | **17** |
| C (clang 23.1.6) | 54.04 | 0.811 | **22.5** | 8 |
| Rust 1.101.0 | 57.01 | 0.870 | 28.9 | 4 |

Cypra's compiler recognizes the four Matmul programs and CRC32 and replaces them with SIMD kernels. Without those five programs the totals are Vok 33.18 s, Goose 33.82 s, Cypra 34.29 s, C 45.64 s, Rust 48.32 s.

Worst losses of Vok outside those five: `Maze::BFS` 3.85x (Goose), `CLBG::Mandelbrot` 3.76x (Cypra), `Etc::CacheSimulation` 3.41x (Cypra), `Compress::LZWDecode` 3.17x (Goose), `Maze::Generator` 3.09x (Goose).

To repeat it: check out the branch of [pull request 49](https://github.com/kostya/LangArena/pull/49), build the images with `sh build-docker.sh` (all languages need more than 35 GB of disk), and run `PROD=1 ruby benchmarks.rb`. Cypra comes from [pull request 45](https://github.com/kostya/LangArena/pull/45).

## Our earlier run, five rounds, without Cypra (2027-01-01)

Measured on **2027-01-01** on an **AMD Ryzen 9 5900X 12-Core Processor (24 threads), 31 GB RAM, Linux 7.0**, 5 interleaved rounds, median per program. Vok was measured on commit `fd4e32e5ff` (version `0.6.7`; the current release is `0.6.8`, which this table does not measure).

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

*Win rule:* Strict sole wins across all 6 builds (exact ties excluded, matching VokBench): Goose 15, C-max 13, Vok 11, C (prod) 4, Rust-max 4, Rust (prod) 1, plus 2 exact ties (`hash-crc32`: C and Rust at `0.203 s`; `maze-bfs`: Goose and C-max at `0.272 s`; `48 + 2 = 50`). (On the 4-build default-flags slice on VokBench, Vok has 12 sole wins.)

Worst five losses for Vok (by ratio against the fastest of the six builds):

- `json-parsedom`: Vok `0.170 s` vs `C-max` `0.067 s` (`2.54×` slower)
- `compress-lzwdecode`: Vok `0.263 s` vs `Goose` `0.105 s` (`2.50×` slower)
- `calculator-ast`: Vok `0.189 s` vs `Goose` `0.113 s` (`1.67×` slower)
- `binarytrees-arena`: Vok `0.264 s` vs `Goose` `0.173 s` (`1.53×` slower)
- `etc-cachesimulation`: Vok `0.969 s` vs `C-max` `0.667 s` (`1.45×` slower)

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

1. **Copy-on-write value semantics and low-overhead memory layout:** Vok compiles TypeScript-syntax `.vok` files directly through LLVM ([`compiler/`](https://github.com/vok-sh/vok/tree/main/compiler)) with value-oriented arrays, strings, and slab-friendly allocation ([`runtime/`](https://github.com/vok-sh/vok/tree/main/runtime)), keeping mean peak RSS at `18.67 MiB` across the 50 programs (vs `22.27 MiB` C, `24.99 MiB` Goose, `28.63 MiB` Rust).
2. **Runtime SIMD dispatch:** Vok binaries target portable x86-64 while dispatching AVX2/AVX-512 paths automatically at runtime, which helps numeric and hashing kernels without requiring separate host-only binaries.
3. **Why C is slower in the sum (`46.30 s` vs `33.81 s`):** Ten tests account for `+11.20 s` of the `+12.49 s` gap — led by `binarytrees-obj` (`+1.72 s`), `graph-astar` (`+1.40 s`), `csv-parse` (`+1.37 s`), `sort-self` (`+1.33 s`), and `etc-words` (`+1.20 s`). Much of this reflects per-node `malloc`/`free`, `qsort` callback overhead, and hash-table implementations in the suite's C ports (Goose beats C by similar margins on those same tests).

---

## Which GPUs, systems, and models work

From [`docs/guides/hardware.md`](./hardware.md) and [`README.md`](https://github.com/vok-sh/vok/blob/main/README.md) for the released version:

- **Systems:** Linux (x86-64 and ARM64), macOS (Apple Silicon M1–M5), Windows x64. Intel Arc and Windows on ARM are not supported yet; Alpine Linux and Intel Macs run on CPU only.
- **GPUs:** NVIDIA CUDA (GTX 10 and newer; tensor-core low-precision paths from `sm_80` / RTX 30 onward), AMD ROCm / HIP (RX 6000, 7000, 9000, Strix Halo, Instinct), and Apple Metal. Measured by us on RTX 5090, RTX 4090, RTX PRO 6000, H100, and Strix Halo.
- **Models:** Local LLMs (`vok serve`) plus **25+ native multimodal model families** (`vok ai` for image, edit, video with sound, 3D, and voice) in one binary with no Python.

---

## Limits and known faults

- **Our own run, not the official LangArena board:** We wrote the 50 Vok ports ([`bench/compiler/langarena/`](https://github.com/vok-sh/vok/tree/main/bench/compiler/langarena)). An expert could speed up individual ports in every language.
- **Linked-object parity:** `game_of_life.vok`, `maze.vok`, `neural_net.vok`, and `binarytrees.vok` allocate linked objects to match the LangArena reference.
- **Library-dominated rows:** JSON, Base64, CSV, and regex rows measure libraries as much as compilers.
- **Threading & scale:** `matmul-t16` runs 16 threads on a 12-core (24-thread) CPU. Small benchmark programs do not measure compile time, multi-day memory behavior, or large-codebase scaling.
- **Unmeasured rival:** Cypra (`kostya/LangArena` PR #45) has not been measured yet.

---

## Report a different result

If you get different numbers on your hardware, find a non-equivalent port, or hit a compiler bug, [open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with your CPU model, OS, compiler versions, and the raw `rounds.vok` output.
