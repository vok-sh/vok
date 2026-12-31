<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/vok-logo-dark.svg">
  <img src="docs/images/vok-logo-light.svg" alt="Vok" width="270">
</picture>

**Zero-Python local LLM & multimodal (image, video, audio, 3D) inference engine — built in a self-hosted LLVM language with TypeScript syntax (`236 KiB` static binaries, `79 ms` live reload, Apache-2.0).**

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

One native binary serves OpenAI, Anthropic, and MCP APIs plus a live `/monitor` dashboard on NVIDIA, AMD and Apple GPUs. On an RTX 5090, one chat with Qwen4-35B-A3B writes [**591.0 tok/s** of prose](https://bench.vok.sh/runs/run-01a2ca66a21ff13a68b9) and [**858.7 tok/s** of code](https://bench.vok.sh/runs/run-01a2ca66a221d0d32039) (Vok 0.6.7 pre-release). **[Speed on your GPU: VokBench](https://bench.vok.sh/models/qwen4-35b-a3b)** · [GPU setup](https://vok.sh/inference):

```sh
vok serve qwen3.5-0.8b          # starter model (CPU or GPU) over OpenAI / Anthropic / MCP API + /monitor
vok serve qwen4-35b-a3b         # Blackwell / Ampere / Ada / ROCm / Metal high-throughput serving
vok models                      # list models that fit your RAM / VRAM
```

The first `vok serve` downloads the AI engine. To install it together with Vok, run: `curl -fsSL https://vok.sh/install | sh -s -- --profile ai`.

<!-- hardware -->
**Vok very likely runs on your GPU.** This is about the engine; each model also needs enough memory.

- **Measured by us:** RTX 5090, RTX 4090, RTX PRO 6000, H100 and Strix Halo ([runs on VokBench](https://bench.vok.sh/llm)); RTX 4060 Laptop and M5 Pro (no current public run)
- **In our daily use, no public run:** RTX 3090, RTX 4070 Ti SUPER, RTX 4080
- **Reported by users:** RTX 5080, GTX 1080 Ti, RX 9070 XT and RX 6800 (on VokBench); RTX 5060 Ti, RTX 3080 Ti, RTX 3060, A10, DGX Spark and M4 Pro (elsewhere)
- **Untested, please try:** RTX 5070 and 5070 Ti, RTX 4060 and 4070, RTX 3070 and 3080, RTX 20, GTX 16, other GTX 10, A100, H200, B200, RX 9070, RX 7000 (RX 7900 XTX), other RX 6000, Instinct MI300X, all other Apple M1 to M5 (M3 Max)
- **Not yet:** Intel Arc ([follow the issue](https://github.com/vok-sh/vok/issues/14)), Windows on ARM. Alpine Linux and Intel Macs use the CPU only.

Use Linux, Windows x64 or macOS with a recent driver (AMD: ROCm on Linux, the HIP SDK on Windows). RTX 20, GTX and RX 6000 cards are slower.

**Out of memory?** Close other programs that use the GPU. Then lower `--slots`, `--context` or `--kv`, or add `--drafts 0 --no-vision`.

**It does not work?** [Open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with the output of `vok doctor` and `vok llm devices`. We want to fix it.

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
# 1. Sub-megabyte static native binary (Linux: ~236 KiB static-pie ELF, zero glibc)
vok init hello && cd hello
vok build --release main.vok -o hello
file hello && ls -lh hello

# 2. Live native web app (79 ms stateful reload, zero React hydration)
vok init my-app --template todo && cd my-app
vok live main.vok

# 3. VokDB (PostgreSQL-16 wire + SIMD columnar SQL + Redis KV in one binary)
vok db serve --port 5432 --kv-port 6379
```

The first run downloads the compiler and native tools (`vok component list` shows their sizes). Cold first builds take ~5–15 s while caching SDK units; subsequent builds finish in ~1 s. Pure-SDK Linux binaries link statically against `runtime/libc/`; web apps (`@vok/app`/`@vok/model`/`@vok/sdk-sql`) use modular shared libraries (or `--single-binary`), and CUDA/ROCm drivers still require `glibc`.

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

Every row below matches a recorded result. Across the 14 server-framework workloads with Vok JS VM results on December 29, the fastest of Node, Bun and Deno was **7.41×** as fast by geometric mean. Four PostgreSQL-backed Fastify workloads returned HTTP 404 under Vok JS VM. Reproduce the suites with `bin/vok bench`. [Framework results](bench/results/app/frameworks.json) · [Benchmarks](docs/operations/benchmarks.md)

| Area | Measured result & condition | Source |
| --- | --- | --- |
| Static release binary (no glibc) | **236 KiB** stripped static-pie ELF from the `start` template | [`compiler/live.json`](bench/results/compiler/live.json) |
| Live native reload (p50 edit to response) | **79 ms** at 800 lines, 202 ms at 12,500 lines, and 908 ms at 100,000 lines. The October 10 production deploy measured 1.86–1.96 s. | [`compiler/live.json`](bench/results/compiler/live.json) |
| Native compute (LangArena, 50 programs) | Total time on December 29 was **39.30 s** for Vok main, 46.91 s for Rust, 46.97 s for C, and **37.12 s** for Goose. Vok led 9 programs outright and Goose led 16. Vok's mean peak RSS was 35.0 MiB. | [VokBench](https://bench.vok.sh/languages) · [`compiler/langarena.json`](bench/results/compiler/langarena.json) |
| HTTP server vs nginx & Caddy | Vok main led 6 of 8 workloads on December 29. Plaintext reached **667,662** req/s on Vok, 533,408 on nginx and 70,503 on Caddy. Caddy led on 1 MiB static files and gzip. | [VokBench](https://bench.vok.sh/web/http) · [`app/http.json`](bench/results/app/http.json) |
| Cooperative tasks vs Go & Rust (Tokio) | One million switches took **34 ms** on Vok, 55 ms on Go 1.27.5 and **22.1 ms** on Rust/Tokio. Memory per task at 100,000 tasks was 4.57 KB, 2.61 KB and **0.41 KB**, respectively. | [VokBench](https://bench.vok.sh/languages/tasks) · [`runtime/tasks.json`](bench/results/runtime/tasks.json) |
| VokDB (SQL, KV & search) | TPC-H SF10 took **1.58×** DuckDB 2.0.1's time on December 29. The December 26 ClickBench 10M and SSB SF10 ratios were 0.563× and 1.53×. On December 29 pgbench ran at **559** vs PostgreSQL 19.0's 363 tps with 16 clients on ZFS. Pipelined SET reached **969k** req/s, beside Redis at 666k and Valkey at 680k. BM25 typeahead took 1.91 ms on VokDB and **0.270 ms** on Tantivy. | [VokBench](https://bench.vok.sh/databases) · [`bench/results/db/`](bench/results/db/) |
| Local LLM serving | RTX 5090, Qwen4-35B-A3B, one chat, Vok 0.6.6 on December 29: 557.5 tok/s of prose and 894.9 of code; seppia 0.8.6: 557.5 and **957.5**. (seppia and Basalt are other inference servers.) On December 23 Basalt was faster than Vok 0.4.16 (617 vs 429 tok/s of prose). 16-chat Qwen3-4B on 4070 TiS: vLLM leads (832 vs 732 tok/s) | [VokBench](https://bench.vok.sh/models/qwen4-35b-a3b) · [`ai/serving.json`](bench/results/ai/serving.json) |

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
| Build a native program | [Language guide](docs/guides/language.md) · [Command line](docs/guides/command-line.md) · [Declarative CLIs](docs/guides/cli.md) · [Coding agent](docs/guides/agent.md) · [Crew of agents](docs/guides/crew.md) · [Editors](docs/guides/editors.md) · [Debugging](docs/guides/debugging.md) · [Packages](docs/guides/packages.md) · [Performance](docs/guides/performance.md) |
| Build a web application | [VokApp guide](docs/guides/app.md) · [Routing](docs/guides/app-routing.md) · [Forms](docs/guides/app-forms.md) · [Live views](docs/guides/app-live.md) · [Access](docs/guides/app-access.md) · [Deploy](docs/guides/app-deploy.md) · [Design screens](docs/guides/design.md) · [Content & Blog CMS](docs/guides/content.md) · [Social & Community](docs/guides/social.md) · [Accounts and sign-in](docs/guides/auth.md) · [Admission](docs/guides/admission.md) · [VHTML reference](docs/reference/vhtml.md) |
| Run apps as native GUI windows or terminal TUIs | [Desktop windows and terminal UIs](docs/guides/desktop-and-tui.md) |
| Use built-in PDF, XLSX, glTF, QUIC, WebRTC, and codecs | [Formats and protocols](docs/guides/formats-and-protocols.md) · [`vok codec`](docs/guides/command-line.md#generate-json-codecs) |
| Model and access application data | [Model your data](docs/guides/model.md) · [Data access](docs/guides/data-access.md) |
| Run and operate the VokDB server | [VokDB server guide](docs/guides/vokdb-server.md) |
| Update to Vok 0.6.0 | [What can break, and how to find it](docs/guides/update-0-6-0.md) |
| Choose models, parts and an engine for 32 GB of VRAM and 64 GB of RAM | [Local AI on 32 GB of VRAM](docs/guides/local-ai-32gb.md) |
| Run Muse-Glimmer-1.5-30B on one RTX 5090 (1 to 32 agents) | [Muse-Glimmer-1.5-30B on RTX 5090](docs/guides/muse-glimmer.md) |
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
