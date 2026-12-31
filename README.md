<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/vok-logo-dark.svg">
  <img src="docs/images/vok-logo-light.svg" alt="Vok" width="270">
</picture>

**Zero-Python local LLM & multimodal (image, video, audio, 3D) inference engine — built in a self-hosted LLVM language with TypeScript syntax (`984 KiB` static binaries, `37 ms` live reload, Apache-2.0).**

[Inference](https://vok.sh/inference) · [VokBench](https://bench.vok.sh) · [Origin Story](https://vok.sh/blog/two-months-with-a-language-nobody-else-uses) · [Playground](https://vok.sh/play) · [Docs](docs/README.md) · [Quickstart](docs/quickstart.md) · [llms.txt](llms.txt) · [Discussions](https://github.com/vok-sh/vok/discussions)

[![Apache-2.0 license](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![Install Vok](https://img.shields.io/badge/install-native%20CLI-6361ce)](https://vok.sh/docs/quickstart)
[![VokBench Leaderboard](https://img.shields.io/badge/VokBench-measured%20runs-10b981)](https://bench.vok.sh)

</div>

## Quick start (60 seconds)

Install the native `vok` CLI (Linux x86-64/ARM64, macOS Apple silicon/Intel, Windows x64 — **no Python, no cloud account**):

```sh
# Linux / macOS
curl -fsSL https://vok.sh/install | sh
# Windows (PowerShell)
irm https://vok.sh/install.ps1 | iex
```

Prefer not to pipe to `sh`? Download a release archive directly and verify its **Ed25519 signature** ([Quickstart](docs/quickstart.md#1-install), pinned keys in [SECURITY.md](SECURITY.md#release-signing-keys)), or [build from source](#build-from-source) (`bin/vok bootstrap`).

### Track 1 — Local LLM Serving (CUDA / ROCm / Metal / CPU)

One native binary serves OpenAI, Anthropic, and MCP APIs plus a live `/monitor` dashboard on NVIDIA, AMD and Apple GPUs. On an RTX 5090, one chat with Qwen4-35B-A3B writes [**557.5 tok/s** of prose](https://bench.vok.sh/runs/lab-q4-5090-20261229-vok-solo-prose) and [**894.9 tok/s** of code](https://bench.vok.sh/runs/lab-q4-5090-20261229-vok-solo-code) (Vok 0.6.6). **[Speed on your GPU: VokBench](https://bench.vok.sh/models/qwen4-35b-a3b)** · [GPU setup](https://vok.sh/inference):

```sh
vok serve qwen3.5-0.8b          # starter model (CPU or GPU) over OpenAI / Anthropic / MCP API + /monitor
vok serve qwen4-35b-a3b         # Blackwell / Ampere / Ada / ROCm / Metal high-throughput serving
vok models                      # list models that fit your RAM / VRAM
```

<!-- hardware -->
**It very likely runs on your GPU.** Vok ran, with at least one model, on these: **measured by us** RTX 5090, RTX 4090, RTX 4060 Laptop, RTX PRO 6000, H100, Strix Halo and M5 Pro; **in our daily use** RTX 3090, RTX 4070 Ti SUPER and RTX 4080; **reported by users** RTX 5080, RTX 5060 Ti, RTX 3080 Ti, RTX 3060, GTX 1080 Ti, A10, DGX Spark, RX 9070 XT, RX 6800 and M4 Pro. **The others below are untested by us.** The same GPU code serves them, so please try yours. [VokBench](https://bench.vok.sh/llm) shows the recorded runs.

- **NVIDIA:** RTX 50 (RTX 5090, 5080, 5070 Ti, 5070, 5060 Ti), RTX 40 (RTX 4090, 4080, 4070, 4060), RTX 30 (RTX 3090, 3080, 3070, 3060), RTX 20, GTX 16 and GTX 10 (GTX 1080 Ti), RTX PRO 6000, DGX Spark, A100, H100, H200, B200
- **AMD:** RX 9000 (RX 9070 XT), RX 7000 (RX 7900 XTX), RX 6000 (RX 6800), Strix Halo, Instinct MI300X
- **Apple:** M1 to M5, also Pro, Max and Ultra (M3 Max, M4 Pro)

Vok runs on Linux, Windows x64 and macOS. Use a recent driver (AMD: ROCm on Linux, the HIP SDK on Windows). `vok llm devices` shows the GPUs that Vok sees. The memory of your card decides which model fits; RTX 20, GTX and RX 6000 cards are slower. With no GPU, most models run on the CPU.

**It does not work?** [Open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with the output of `vok doctor` and `vok llm devices`. We want to fix it.

**Not yet:** Intel Arc ([follow the issue](https://github.com/vok-sh/vok/issues/14)) and Windows on ARM. Alpine Linux and Intel Macs use the CPU only.

<!-- /hardware -->

### Track 2 — Local Multimodal AI: Image, Video, 3D, Voice & OCR (`@vok/ai-media`)

Runs **25+ native multimodal model families** in-process on GPU (CUDA / ROCm / Metal) with **zero Python, zero PyTorch, and zero ComfyUI**:
- **Supported models:** `h3-image`, `flux3-klein`, `z-image-turbo`, `krea2-turbo` (image & edit/inpaint/outpaint) · `ltx2-5-distilled`, `h3` (video with sound) · `vosr2`, `cutout` (upscale & alpha cutout) · `pixal3d`, `resplat`, `mira-scene` (3D GLB/rigging & Gaussian splats) · `omnivoice`, `zonos3-mini`, `nemotron-asr` (voice cloning, TTS & ASR) · `acestep`, `stable-audio-3-medium`, `paddleocr-vl-1.6`.
- **On the GPU from end to end:** a video upscale goes from the GPU tensor through NVIDIA VSR to NVENC in one process, and idle weights wait in pinned host RAM.

```sh
vok ai image "red fox in snow, 35mm film" --model h3-image --size 1024x1024 --out fox.png
vok ai video "red fox running through snow" --model ltx2-5-distilled --frames 97 --out fox.mp4
vok ai upscale fox.png --model vosr2 --out fox-2x.png
vok ai object fox.png --model pixal3d --rig --out fox.glb
vok ai speak "Hello from native Vok" --model omnivoice --out hello.wav
vok ai transcribe meeting.m4a --model nemotron-asr
```

See the **[Multimodal AI guide](docs/guides/ai-media.md)** for the full model catalog and CLI options (`--steps`, `--seed`, `--ref`, `--lora`, `--workflow`, `--voice`, `--describe`, `--triangles`, `--gaussians`).

### Track 3 — Native TypeScript/Vok Compiler, Live Web Apps & VokDB

```sh
# 1. Sub-megabyte static native binary (Linux: ~984 KiB static-pie ELF, zero glibc)
vok init hello && cd hello
vok build --release main.vok -o hello
file hello && ls -lh hello

# 2. Live native web app (37 ms stateful reload, zero React hydration)
vok init my-app --template todo && cd my-app
vok live main.vok

# 3. VokDB (PostgreSQL-16 wire + SIMD columnar SQL + Redis KV in one binary)
vok db serve --port 5432 --kv-port 6379
```

The first run downloads the compiler and native tools (v0.6.1 Linux x64: ~114 MiB download, ~370 MiB on disk across `core`, `compiler`, and `native`; check exact sizes for your platform with `vok component list`). Cold first builds take ~5–15 s while caching SDK units; subsequent builds finish in ~1 s. Pure-SDK Linux binaries link statically against `runtime/libc/`; web apps (`@vok/app`/`@vok/model`/`@vok/sdk-sql`) use modular shared libraries (or `--single-binary`), and CUDA/ROCm drivers still require `glibc`.

## The language behind it

Vok compiles TypeScript (`.ts`) and Vok (`.vok`) through LLVM to standalone native binaries with its own freestanding C library (`runtime/libc/`), cooperative `World` tasks, GPU kernel compiler (`hw/`), and stateful live web reload (`.vhtml`). Values (`type`, `string`, `bytes`, `Vec<T>`) are copy-on-write with zero global GC pauses and call-site `mut` aliasing rejection (`E_BORROW`), while opt-in `class` (`Ref<T>`) handles shared mutable graphs in a thread-isolated per-World GC:

```typescript vok
// hello.vok — CoW values + call-site mut exclusivity, compiled to a static native binary (no glibc, no VM)
type Counter = { hits: i64; };

function merge(dst: mut Counter, src: Counter): i64 {
    dst.hits += src.hits;
    return dst.hits;
}

function main(): void {
    let total: Counter = { hits: 1 };
    const batch: Counter = { hits: 41 };
    console.log(`hits=${string(merge(total, batch))}`); // merge(total, total) is rejected at compile time (E_BORROW)
}
```

**Coming from TypeScript / Node / Next.js?**
- **`.vok`** → compiled natively through LLVM (static native binary) with `mut` aliasing checks (`E_BORROW`), `T throws E`, and GPU kernels.
- **`.ts` (with `"vok"` in `package.json`, no npm imports)** → compiled natively through LLVM; use `node:*` / Web APIs ([TypeScript differences](docs/reference/typescript.md)).
- **`.ts` importing third-party npm packages** → runs in-process via `@vok/vm` (**Preview**).
- **`.vhtml` live pages** → work in both `.vok` (`--template todo`) and `.ts` (`--template todo-ts`, [Todo lab](docs/labs/todo-app.md)): server-rendered and patched over one WebSocket (`/_s`) with zero React hydration.
- **Using a coding agent?** Point it at [`llms.txt`](llms.txt) (2 KB cheat sheet) or [vok.sh/llms-compact.txt](https://vok.sh/llms-compact.txt) (4 KB compact spec; full docs at [vok.sh/llms.txt](https://vok.sh/llms.txt)). For a complete open-source sample app, see [vok-sh/vokbench](https://github.com/vok-sh/vokbench) ([bench.vok.sh](https://bench.vok.sh)).

## Benchmarks

Every row below matches its recorded result in [`bench/results/`](bench/results/), [VokBench](https://bench.vok.sh) or a model card, including rows where another tool wins (note: Express, Fastify and Nest running on the embedded JS VM are currently **5.57× geometric mean behind the fastest of Node/Bun/Deno** across all 18 tests — 2.6–8.6× slower per test — in [`app/frameworks.json`](bench/results/app/frameworks.json), and older `source: "migrated"` JSON files predate the open-source rebrand). Reproduce runnable suites locally with `bin/vok bench` ([Benchmarks](docs/operations/benchmarks.md)).

| Area | Measured result & condition | Source |
| --- | --- | --- |
| Static release binary (no glibc) | **984 KiB** stripped static-pie ELF (`examples/start/main.vok`) | [`compiler/live.json`](bench/results/compiler/live.json) |
| Live native reload (p50 edit to response) | **37 ms** at 800 lines, 154 ms at 12,500 lines, 680 ms at 100,000 lines; **1.86–1.96 s** production deploy (`migrated`, 2026-10-10) | [`compiler/live.json`](bench/results/compiler/live.json) |
| Native compute (LangArena, 50 programs) | Vok 0.6.1 total **38.09 s** (ahead of Rust 46.83 s and C 47.06 s; **behind** Goose **37.43 s**; 7 unique fastest programs vs Goose 21, 2 ties; 4 Vok modules covering 7 of the 50 programs use an arena array, and excluding those 7 Vok still leads C 34.2 s vs 41.8 s), 20.9 MiB mean peak RSS | [VokBench](https://bench.vok.sh/languages) · [`compiler/langarena.json`](bench/results/compiler/langarena.json) |
| HTTP server vs nginx & Caddy | Vok 0.6.1 leads 5 of 8 workloads (plaintext **667,709** vs nginx 547,521 and Caddy 142,860 req/s; 304, 1 KiB static, reverse proxy, TLS 1.3); **behind** on 64 KiB static, 1 MiB static and gzip | [VokBench](https://bench.vok.sh/web/http) · [`app/http.json`](bench/results/app/http.json) |
| Cooperative tasks vs Go & Rust (Tokio) | 1M switches: **34 ms** vs Go 1.27.5's 55 ms and Rust/Tokio's **22.3 ms**; memory at 100K tasks: 4.57 KB vs Go's 2.61 KB and Rust/Tokio's **0.41 KB** | [VokBench](https://bench.vok.sh/languages/tasks) · [`runtime/tasks.json`](bench/results/runtime/tasks.json) |
| VokDB (SQL, KV & search) | ClickBench 10M **0.563×** DuckDB 2.0.1 (29/41 wins), **behind** DuckDB on TPC-H SF10 (**1.30×**, 3/22) and SSB SF10 (**1.53×**, 1/13); pgbench 16-client **2,519** vs PostgreSQL 19.0 1,169 tps (**behind** at 1-client: 272 vs **304** tps, load 1.34 vs **1.02** s); KV plain SET synced 127k vs Redis 8.12.2 **131k** & Valkey 9.2.2 129k req/s (**behind** on pipelined-16 SET: 499k vs Valkey **666k** / Redis 652k); BM25 search **behind** Tantivy 0.27.0 (exact 0.467 vs **0.064** ms, typeahead 9.18 vs **0.272** ms p50) | [VokBench](https://bench.vok.sh/databases) · [`bench/results/db/`](bench/results/db/) |
| Local LLM serving | RTX 5090, Qwen4-35B-A3B, one chat, Vok 0.6.6 on December 29: 557.5 tok/s of prose and 894.9 of code; seppia 0.8.6: 557.5 and **957.5**. On December 23 Basalt was faster than Vok 0.4.16 (617 vs 429 tok/s of prose). 16-chat Qwen3-4B on 4070 TiS: vLLM leads (832 vs 732 tok/s) | [VokBench](https://bench.vok.sh/models/qwen4-35b-a3b) · [`ai/serving.json`](bench/results/ai/serving.json) |

## Maturity (Developer Preview `0.y.z`)

Giz Inc. runs [giz.ai](https://giz.ai) on Vok every day (GPU inference fleet, 85M+-row VokDB warehouse, game servers, [vok.sh](https://vok.sh)). Syntax, ABI, and library names still change before `1.0` ([Vok in Production](docs/production.md#maturity-and-risk)).

| Subsystem | Status | Notes |
| --- | --- | --- |
| Compiler, LLVM codegen, runtime, SDK (`compiler/`, `runtime/`, `sdk/`) | **In daily production use** | Two-stage self-hosted LLVM bootstrap; pin exact `0.y.z` versions in CI |
| GPU kernels, local LLM & media inference (`hw/`, `ai/`) | **In daily production use** | NVIDIA RTX 30, 40 and 50 in production; [other NVIDIA, AMD and Apple GPUs](docs/guides/hardware.md#gpu-backends-vokhwgpu-vokhwkernel) very likely run |
| VokDB, VokFS, storage (`db/`, `fs/`, `storage/`, `model/`) | **In daily production use** | PostgreSQL 16 wire protocol + columnar analytics (`85M+` rows on giz.ai) |
| Live web apps & WebGPU surfaces (`app/`) | **In daily production use** | Powers `vok.sh`, `bench.vok.sh`, and `giz.ai/ai-game/` |
| Browser engine & polyglot VM (`browser/`, `vm/`) | **Preview** | Test target sites and third-party Node/Python packages before rollout |

## Choose a path

| You want to | Start here |
| --- | --- |
| Know why Vok exists and how it compares with Rust, Mojo, TypeScript, Python and others | [Why Vok](docs/why-vok.md) |
| Check maturity, risks, and what runs on it in production | [Vok in Production](docs/production.md) |
| Install Vok and run a first program | [Quickstart](docs/quickstart.md) |
| Learn the platform in order | [Learn](docs/learning.md) |
| Build a native program | [Language guide](docs/guides/language.md) · [Command line](docs/guides/command-line.md) · [Declarative CLIs](docs/guides/cli.md) · [Coding agent](docs/guides/agent.md) · [Editors](docs/guides/editors.md) · [Debugging](docs/guides/debugging.md) · [Packages](docs/guides/packages.md) · [Performance](docs/guides/performance.md) |
| Build a web application | [VokApp guide](docs/guides/app.md) · [Routing](docs/guides/app-routing.md) · [Forms](docs/guides/app-forms.md) · [Live views](docs/guides/app-live.md) · [Access](docs/guides/app-access.md) · [Deploy](docs/guides/app-deploy.md) · [Design screens](docs/guides/design.md) · [Content & Blog CMS](docs/guides/content.md) · [Social & Community](docs/guides/social.md) · [Accounts and sign-in](docs/guides/auth.md) · [Admission](docs/guides/admission.md) · [VHTML reference](docs/reference/vhtml.md) |
| Run apps as native GUI windows or terminal TUIs | [Desktop windows and terminal UIs](docs/guides/desktop-and-tui.md) |
| Use built-in PDF, XLSX, glTF, QUIC, WebRTC, and codecs | [Formats and protocols](docs/guides/formats-and-protocols.md) · [`vok codec`](docs/guides/command-line.md#generate-json-codecs) |
| Model and access application data | [Model your data](docs/guides/model.md) · [Data access](docs/guides/data-access.md) |
| Run and operate the VokDB server | [VokDB server guide](docs/guides/vokdb-server.md) |
| Update to Vok 0.6.0 | [What can break, and how to find it](docs/guides/update-0-6-0.md) |
| Use GPUs, sensors, and freestanding targets | [Hardware](docs/guides/hardware.md) · [Freestanding CPUs](docs/guides/hardware.md#freestanding-cpus) |
| Use JavaScript, Python, C or C++ | [Language interop](docs/guides/javascript-python.md) · [C and C++](docs/guides/c-cpp.md) |
| Run language models or browse docs on vok.sh | [Vok Inference](https://vok.sh/inference) · [Vok docs](https://vok.sh/docs) |
| Browse examples or a complete sample app | [Examples](examples/README.md) · [Labs](docs/labs/) · [vok-sh/vokbench](https://github.com/vok-sh/vokbench) |

Exact rules live in the [Reference](docs/reference/README.md); implementation details in
[Platform architecture](docs/internals/platform.md), [Repository structure](docs/internals/repository.md) and
[Internals](docs/README.md#internals).

## What is included

Everything in this repository is Apache-2.0 and builds and runs with no external runtime or cloud account.

| Area | Packages | Provides |
| --- | --- | --- |
| Language and runtime | [`compiler`](compiler/README.md) · [`runtime`](runtime/README.md) · [`sdk`](sdk/README.md) | Native LLVM compilation, fixed-width values, `T throws E` typed errors, tasks, effects, freestanding C library and live code updates |
| Development tools | [`tools`](tools/README.md) | `vok init`, `run`, `live`, `check`, `test`, `fmt`, `build`, `codec`, `structure`, `profile`, `debug` (DWARF/DAP), `lsp`, and release packaging |
| AI inference | [`ai`](ai/README.md) | Local LLM serving (`vok serve`, OpenAI/Anthropic/MCP APIs), diffusion image/video/audio/3D inference, agent harness and ML utilities |
| Database, FS and storage | [`db`](db/README.md) · [`fs`](fs/README.md) · [`storage`](storage/README.md) · [`model`](model/README.md) | VokDB (PostgreSQL 16 wire protocol, MVCC, SIMD columnar SQL), VokFS, object/block storage, typed schemas and row/field policies |
| VokApp and browser | [`app`](app/README.md) · [`browser`](browser/README.md) | `.vhtml` server-rendered pages, typed routes, forms, actions, passkey/OAuth authentication, live views, `--terminal` TUI and pure native OS windows, and HTML5/CSS engine |
| VokHW | [`hw`](hw/README.md) | Cross-vendor CPU/GPU discovery, GPU kernel compiler and driver loader (CUDA PTX, AMD ROCm, Apple Metal), video codecs and hardware telemetry |
| Polyglot VM | [`vm`](vm/README.md) | JavaScript/TypeScript, Python 3 (preview, simple programs; `libvokpython`), WebAssembly SIMD, Lua 5.1 and Node-API (`libvoknapi`) coroutine bridges |

Prebuilt modular binaries for all targets are distributed from [vok.sh/packages](https://vok.sh/packages).

## Build from source

Read [the contributor guide](CONTRIBUTING.md#build-and-test) for prerequisites, bootstrap, formatting and test commands.
The shortest source checkout loop (bootstrapping the compiler and building the CLI from source takes a few minutes on the first cold run; subsequent incremental runs finish in ~1 s) is:

```sh
# Ubuntu 24.04 / Debian 13+ prerequisites (LLVM 15+ required, 18+ recommended;
# on Debian 12 install clang-18 lld-18 from apt.llvm.org and set VOK_CLANG=clang-18):
sudo apt install clang lld cmake xz-utils zstd curl libssl-dev libsqlite3-dev

bin/vok bootstrap
bin/vok test language
bin/vok structure
```

The [bootstrap verification guide](bootstrap/README.md) covers both LLVM IR seeds, shallow clones,
the zero-dependency C99 source-only bootstrap (`bin/vok bootstrap --from-stage0`,
[`bootstrap/stage0/`](bootstrap/stage0/README.md)), and the byte comparison of successive compiler builds.
With `--from-stage0`, neither `.ll.xz` seed is read; only the host C99 compiler, `clang`/LLVM, and OS remain trusted inputs.

The [documentation contract](docs/DOCUMENTATION.md) gives every fact one owner: user tasks in `docs/guides`, exact
contracts in `docs/reference`, implementation in `docs/internals`, measured results in `docs/operations`, and
walkthroughs in `docs/labs`.

## Community and license

Ask questions in [Discussions](https://github.com/vok-sh/vok/discussions), report bugs in
[Issues](https://github.com/vok-sh/vok/issues), and report vulnerabilities using [SECURITY.md](SECURITY.md), never
in a public issue. See [CONTRIBUTING.md](CONTRIBUTING.md) before sending a change, [GOVERNANCE.md](GOVERNANCE.md) for
who decides and how releases are made, and the [changelog](https://vok.sh/changelog) for release notes.

This repository is [Apache-2.0](LICENSE) — including `ai/`, `db/`, `fs/`, and `storage/`. Check [NOTICE](NOTICE) and [REUSE.toml](REUSE.toml) for third-party terms.

## Migrating from Gizlang

Gizlang is now **Vok**: `giz` → `vok`, `.giz` → `.vok`, and `@giz/*` → `@vok/*` ([vok.sh](https://vok.sh)).
To upgrade an existing `~/.giz` install and keep your apps, models, and caches, run the Vok installer (`curl -fsSL https://vok.sh/install | sh` on Linux/macOS, or `irm https://vok.sh/install.ps1 | iex` on Windows), or `giz upgrade`. See [What changed](https://vok.sh/renamed).
