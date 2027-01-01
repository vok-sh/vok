<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/vok-logo-dark.svg">
  <img src="docs/images/vok-logo-light.svg" alt="Vok" width="240">
</picture>

**The local AI server for many coding agents at once — one binary, no Python (Apache-2.0).**

[Quick start](#quick-start) · [Multimodal AI](#multimodal-ai) · [Language & VokDB](#language-web-apps-and-vokdb) · [VokBench](https://bench.vok.sh) · [Docs](docs/README.md) · [llms.txt](llms.txt)

[![Apache-2.0 license](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![VokBench Leaderboard](https://img.shields.io/badge/VokBench-measured%20runs-10b981)](https://bench.vok.sh)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/readme-scaling-dark.svg">
  <img src="docs/images/readme-scaling-light.svg" alt="Qwen4-35B-A3B scaling from 1 to 32 concurrent users on one RTX 5090. Basalt leads at 1 and 4 users (617 vs 591; 1,138 vs 1,123 tok/s). Vok leads from 8 to 32 users, reaching 3,395 tok/s at 32 users." width="860">
</picture>

<sub>Published <a href="https://bench.vok.sh/models/qwen4-35b-a3b">VokBench</a> runs on one RTX 5090 (Qwen4-35B-A3B, 4-bit). At 1 and 4 users, Basalt <code>main 65d4735</code> (2026-12-23) is faster (<a href="https://bench.vok.sh/runs/lab-q4-5090-20261223-basalt-solo-prose">617</a> vs <a href="https://bench.vok.sh/runs/run-01a2ca66a21ff13a68b9">591</a>; <a href="https://bench.vok.sh/runs/lab-q4-5090-20261223-basalt-parallel-4x">1,138</a> vs <a href="https://bench.vok.sh/runs/run-01a2ca66a22d1f0a9697">1,123</a> tok/s). From 8 to 32 users, Vok 0.6.7 (<code>e76763f1a3</code>, 2026-12-31) leads (<a href="https://bench.vok.sh/runs/run-01a2ca66a22fbfebe7ae">1,714</a>, <a href="https://bench.vok.sh/runs/run-01a2ca66a232abd2fb56">2,443</a>, <a href="https://bench.vok.sh/runs/run-01a2ca66a23516b882d3">3,395</a> tok/s vs Basalt <a href="https://bench.vok.sh/runs/lab-q4-5090-20261223-basalt-parallel-32x">2,908</a>, seppia 0.8.6 (2026-12-29) <a href="https://bench.vok.sh/runs/run-01a2c102281a2dccb507">2,332</a>, llama.cpp b13807 (2026-12-29) <a href="https://bench.vok.sh/runs/run-01a2c3e333292714c067">1,151</a>). Newer engine versions can be faster.</sub>

</div>

## Quick start

Install Vok with the AI engine (Linux x86-64/ARM64, macOS Apple silicon/Intel, Windows x64 — **no Python, no cloud account**):

```sh
# Linux / macOS
curl -fsSL https://vok.sh/install | sh -s -- --profile ai
# Windows (PowerShell)
$env:VOK_INSTALL_PROFILE='ai'; irm https://vok.sh/install.ps1 | iex
```

Start a local OpenAI, Anthropic, and MCP server with a live `/monitor` dashboard and connect a coding agent:

```sh
vok serve qwen4-35b-a3b          # high-throughput serving on CUDA / ROCm / Metal
vok serve qwen3.5-0.8b           # smaller starter model (CPU or GPU)
vok llm connect claude --url http://127.0.0.1:8000 --write --verify
vok models                       # list models that fit your RAM / VRAM
```

**Guides:** [Muse-Glimmer-1.5-30B (1 to 32 agents on RTX 5090)](docs/guides/muse-glimmer.md) · [Local AI on 32 GB VRAM + 64 GB RAM](docs/guides/local-ai-32gb.md) · [GPU setup](https://vok.sh/inference) · [Ed25519 release verification](docs/quickstart.md#1-install) ([keys](SECURITY.md#release-signing-keys))

**GPUs:** NVIDIA CUDA, AMD ROCm/HIP, and Apple Metal — measured on RTX 5090, RTX 4090, RTX PRO 6000, H100, and Strix Halo ([runs on VokBench](https://bench.vok.sh/llm)); Intel Arc is not supported yet.

<details>
<summary>Full GPU compatibility list and troubleshooting</summary>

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

</details>

## Multimodal AI

`vok ai` runs **25+ native multimodal model families** in-process on GPU (CUDA / ROCm / Metal) with no Python, PyTorch, or ComfyUI: `h3-image`, `flux3-klein`, `z-image-turbo`, `krea2-turbo` (image & edit), `ltx2-5-distilled`, `h3` (video with sound), `vosr2`, `cutout` (upscale & cutout), `pixal3d`, `resplat`, `mira-scene` (3D GLB & Gaussian splats), `omnivoice`, `zonos3-mini`, `nemotron-asr` (TTS & ASR), `acestep`, `stable-audio-3-medium`, and `paddleocr-vl-1.6`.

```sh
vok ai image "red fox in snow, 35mm film" --model h3-image --size 1024x1024 --out fox.png
vok ai video "red fox running through snow" --model ltx2-5-distilled --frames 97 --out fox.mp4
vok ai upscale fox.png --model vosr2 --out fox-2x.png
vok ai object fox.png --model pixal3d --rig --out fox.glb
vok ai speak "Hello from native Vok" --model omnivoice --out hello.wav
vok ai transcribe meeting.m4a --model nemotron-asr
```

Full catalog and flags: [Multimodal AI guide](docs/guides/ai-media.md).

## Language, web apps, and VokDB

Vok is built in its own self-hosted LLVM language with TypeScript syntax (`.vok` and `.ts`), copy-on-write values, call-site `mut` aliasing checks (`E_BORROW`), cooperative `World` tasks, GPU kernels (`hw/`), live web pages (`.vhtml`), and a built-in database (`VokDB`). To install only the base CLI without the AI engine, run `curl -fsSL https://vok.sh/install | sh`.

```sh
# Static native binary (Linux: ~236 KiB static-pie ELF, zero glibc)
vok init hello && cd hello && vok build --release main.vok -o hello

# Live native web app (79 ms stateful reload, zero React hydration)
vok init my-app --template todo && cd my-app && vok live main.vok

# VokDB (PostgreSQL-16 wire + SIMD columnar SQL + Redis KV in one binary)
vok db serve --port 5432 --kv-port 6379
```

- **TypeScript & `.vhtml`:** `.ts` files without third-party npm imports compile natively through LLVM ([TypeScript differences](docs/reference/typescript.md)); third-party npm imports run via `@vok/vm` (**Preview**). Live `.vhtml` pages work in `.vok` and `.ts` ([Todo lab](docs/labs/todo-app.md)).
- **Coding agents & sample app:** point agents at [`llms.txt`](llms.txt) or [vok.sh/llms-compact.txt](https://vok.sh/llms-compact.txt). Complete open-source sample app: [vok-sh/vokbench](https://github.com/vok-sh/vokbench) ([bench.vok.sh](https://bench.vok.sh)) · [Origin story](https://vok.sh/blog/two-months-with-a-language-nobody-else-uses) · [Playground](https://vok.sh/play).

## Benchmarks

Every row matches a recorded result. Across 14 server-framework workloads with Vok JS VM on December 29, the fastest of Node, Bun and Deno was **7.41×** as fast by geometric mean (four PostgreSQL-backed Fastify workloads returned HTTP 404 under Vok JS VM). Reproduce with `bin/vok bench`. [Framework results](bench/results/app/frameworks.json) · [Benchmarks](docs/operations/benchmarks.md)

| Area | Measured result & condition | Source |
| --- | --- | --- |
| Local LLM serving (RTX 5090, Qwen4-35B-A3B, 4-bit) | 1 user prose: Basalt `main 65d4735` (Dec 23) **617** vs Vok 0.6.7 (`e76763f1a3`, Dec 31) **591** and seppia 0.8.6 (Dec 29) 558 tok/s. 32 users: Vok **3,395**, Basalt 2,908, seppia 2,332, llama.cpp b13807 1,151 tok/s. One-user code: seppia **958** vs Vok 859 tok/s. 16-chat Qwen3-4B on 4070 TiS: vLLM leads (832 vs 732 tok/s). | [VokBench](https://bench.vok.sh/models/qwen4-35b-a3b) · [`ai/serving.json`](bench/results/ai/serving.json) |
| Static release binary (no glibc) | **236 KiB** stripped static-pie ELF from the `start` template | [`compiler/live.json`](bench/results/compiler/live.json) |
| Live native reload (p50 edit to response) | **79 ms** at 800 lines, 202 ms at 12,500 lines, 908 ms at 100,000 lines | [`compiler/live.json`](bench/results/compiler/live.json) |
| Native compute (LangArena, 50 programs) | Dec 29 total: **37.12 s** Goose, **39.30 s** Vok main (35.0 MiB mean peak RSS), 46.91 s Rust, 46.97 s C | [VokBench](https://bench.vok.sh/languages) · [`compiler/langarena.json`](bench/results/compiler/langarena.json) |
| HTTP server vs nginx & Caddy | Dec 29 plaintext: **667,662** req/s Vok, 533,408 nginx, 70,503 Caddy (Vok led 6 of 8; Caddy led 1 MiB static and gzip) | [VokBench](https://bench.vok.sh/web/http) · [`app/http.json`](bench/results/app/http.json) |
| Cooperative tasks vs Go & Rust (Tokio) | 1M switches: **22.1 ms** Rust/Tokio, **34 ms** Vok, 55 ms Go 1.27.5 (memory/task at 100k: **0.41 KB**, 4.57 KB, 2.61 KB) | [VokBench](https://bench.vok.sh/languages/tasks) · [`runtime/tasks.json`](bench/results/runtime/tasks.json) |
| VokDB (SQL, KV & search) | TPC-H SF10 **1.58×** DuckDB 2.0.1 (Dec 29); pgbench 16 clients **559** vs PostgreSQL 19.0 363 tps; pipelined SET **969k** vs Valkey 680k / Redis 666k; BM25 typeahead 1.91 ms vs Tantivy **0.270 ms** | [VokBench](https://bench.vok.sh/databases) · [`bench/results/db/`](bench/results/db/) |

## Maturity (`0.y.z`)

Giz Inc. runs [giz.ai](https://giz.ai), [vok.sh](https://vok.sh), and [bench.vok.sh](https://bench.vok.sh) on Vok daily. Syntax, ABI, and library names still change before `1.0` ([Vok in Production](docs/production.md#maturity-and-risk)).

| Subsystem | Status | Packages |
| --- | --- | --- |
| AI inference & GPU kernels | **In daily production use** | [`ai`](ai/README.md) · [`hw`](hw/README.md) |
| Compiler, runtime, SDK & CLI | **In daily production use** | [`compiler`](compiler/README.md) · [`runtime`](runtime/README.md) · [`sdk`](sdk/README.md) · [`tools`](tools/README.md) |
| VokDB, VokFS, storage & models | **In daily production use** | [`db`](db/README.md) · [`fs`](fs/README.md) · [`storage`](storage/README.md) · [`model`](model/README.md) |
| Live web apps & native windows | **In daily production use** | [`app`](app/README.md) |
| Browser engine & polyglot VM | **Preview** | [`browser`](browser/README.md) · [`vm`](vm/README.md) |

## Docs and guides

- **AI & hardware:** [Muse-Glimmer-1.5-30B on RTX 5090](docs/guides/muse-glimmer.md) · [Local AI on 32 GB VRAM](docs/guides/local-ai-32gb.md) · [Multimodal AI](docs/guides/ai-media.md) · [Coding agent](docs/guides/agent.md) · [Crew of agents](docs/guides/crew.md) · [Hardware](docs/guides/hardware.md)
- **Start & reference:** [Quickstart](docs/quickstart.md) · [Why Vok](docs/why-vok.md) · [Learn](docs/learning.md) · [Reference](docs/reference/README.md) · [Examples](examples/README.md) · [Labs](docs/labs/) · [Updating to 0.6.0](docs/guides/update-0-6-0.md)
- **Language, web & data:** [Language](docs/guides/language.md) · [CLI](docs/guides/command-line.md) · [VokApp](docs/guides/app.md) · [Desktop & TUI](docs/guides/desktop-and-tui.md) · [VokDB server](docs/guides/vokdb-server.md) · [Data model](docs/guides/model.md) · [JS/Python interop](docs/guides/javascript-python.md) · [C/C++](docs/guides/c-cpp.md)
- **Architecture:** [Platform](docs/internals/platform.md) · [Repository](docs/internals/repository.md) · [Documentation contract](docs/DOCUMENTATION.md) · [Prebuilt packages](https://vok.sh/packages)

## Build from source

See [CONTRIBUTING.md](CONTRIBUTING.md#build-and-test) for prerequisites and [bootstrap/README.md](bootstrap/README.md) for the C99 source-only bootstrap (`bin/vok bootstrap --from-stage0`).

```sh
# Ubuntu 24.04 / Debian 13+ (LLVM 15+ required, 18+ recommended)
sudo apt install clang lld cmake xz-utils zstd curl libssl-dev libsqlite3-dev

bin/vok bootstrap
bin/vok test language
bin/vok structure
```

## Community and license

[Discussions](https://github.com/vok-sh/vok/discussions) · [Issues](https://github.com/vok-sh/vok/issues) · [Security](SECURITY.md) · [Governance](GOVERNANCE.md) · [Changelog](https://vok.sh/changelog)

Apache-2.0 — see [LICENSE](LICENSE), [NOTICE](NOTICE), and [REUSE.toml](REUSE.toml).

## Migrating from Gizlang

Gizlang is now **Vok** (`giz` → `vok`, `.giz` → `.vok`, `@giz/*` → `@vok/*`). Run the Vok installer above or `giz upgrade` to keep existing apps, models, and caches. See [What changed](https://vok.sh/renamed).
