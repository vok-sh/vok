<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/vok-logo-dark.svg">
  <img src="docs/images/vok-logo-light.svg" alt="Vok" width="240">
</picture>

**Local AI server for concurrent coding agents, built in its own LLVM language — one binary, no Python (Apache-2.0, `0.y.z` developer preview).**

[Quick start](#quick-start) · [Multimodal AI](#multimodal-ai) · [Language & VokDB](#language-web-apps-and-vokdb) · [VokBench](https://bench.vok.sh) · [Docs](docs/README.md) · [llms.txt](llms.txt)

[![Apache-2.0 license](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![VokBench Leaderboard](https://img.shields.io/badge/VokBench-measured%20runs-10b981)](https://bench.vok.sh)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/readme-scaling-dark.svg">
  <img src="docs/images/readme-scaling-light.svg" alt="Qwen4-35B-A3B scaling from 1 to 32 concurrent users on one RTX 5090 (2026-12-31, 3-run medians). Basalt 0.12.0 leads at 1 and 4 users (693 vs 588; 1,198 vs 993 tok/s). Tied at 8 (1,681 vs 1,677). Vok 0.6.7 leads at 16 and 32 users, reaching 3,582 vs 3,408 tok/s (+5%)." width="860">
</picture>

<sub>Chart: 3-run medians on one RTX 5090 on 2026-12-31 (Qwen4-35B-A3B, 4-bit, 32K context), Vok 0.6.7 (<code>413efdfd87</code>), Basalt 0.12.0 (<code>09a63c2896</code>), seppia 0.8.7, llama.cpp b13852. A second comparison on 2027-01-01 with other prompts was level at 32 users (table below).</sub>

</div>

**Qwen4-35B-A3B, 32 users at once, tokens per second** (2027-01-01, medians of 3, builds just before Vok 0.6.8, which has the same changes; [raw rounds and commands](bench/ai/serving/users-32/README.md), [where Vok loses](https://bench.vok.sh/guides/run-qwen4-35b-a3b-locally)):

| GPU | Vok | Fastest other engine | llama.cpp b13879 |
| --- | ---: | ---: | ---: |
| RTX 4090 (24 GB) | **1,849** | seppia 0.8.7: 1,620 | 609 |
| RTX 3090 (24 GB) | **1,347** | seppia 0.8.7: 1,261 | 514 |
| RTX 5090 (32 GB) | 3,416 | Basalt 0.12.0: **3,423** | — |

For one user, seppia is faster on the RTX 4090 and RTX 3090, and Basalt on the RTX 5090.

## Quick start

Install Vok with the AI engine (Linux x86-64/ARM64, macOS Apple silicon/Intel, Windows x64):

```sh
# Linux / macOS
curl -fsSL https://vok.sh/install | sh -s -- --profile ai
export PATH="$HOME/.vok/bin:$PATH"   # or open a new terminal
# Windows (PowerShell)
$env:VOK_INSTALL_PROFILE='ai'; irm https://vok.sh/install.ps1 | iex
```

List models that fit your machine, start one local OpenAI/Anthropic/MCP server (with `/monitor` on `:8000`), and connect a coding agent in a second terminal once the server is ready:

```sh
vok models                       # list models that fit your RAM / VRAM
vok serve qwen3.5-0.8b           # starter model (add --cpu on CPU-only machines); or qwen4-35b-a3b on 32 GB+ GPU
vok llm connect claude --url http://127.0.0.1:8000 --write --verify  # writes agent config and checks connection
```

**Guides:** [LangArena: 50 programs against C, Rust, Goose and Cypra](docs/guides/langarena.md) · [Docs site to clean Markdown](docs/guides/scrape.md) · [Many users or agents on one GPU](docs/guides/many-users.md) · [Muse-Glimmer-1.5-30B (1 to 32 agents on RTX 5090)](docs/guides/muse-glimmer.md) · [Local AI on 32 GB VRAM + 64 GB RAM](docs/guides/local-ai-32gb.md) · [GPU setup](https://vok.sh/inference) · [Ed25519 release verification](docs/quickstart.md#1-install) ([keys](SECURITY.md#release-signing-keys))

**GPUs:** NVIDIA CUDA, AMD ROCm/HIP, and Apple Metal — measured on RTX 5090, RTX 4090, RTX 3090, RTX PRO 6000, H100, and Strix Halo ([runs on VokBench](https://bench.vok.sh/llm)); Intel Arc is not supported yet.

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

`vok ai` runs **25+ native multimodal model families** in-process on GPU (CUDA / ROCm / Metal): image & edit, video with sound, upscale & cutout, 3D GLB & Gaussian splats, TTS & ASR, audio, and OCR ([full catalog and flags](docs/guides/ai-media.md)).

```sh
vok ai image "red fox in snow, 35mm film" --model h3-image --size 1024x1024 --out fox.png
vok ai video "red fox running through snow" --model ltx2-5-distilled --frames 97 --out fox.mp4
vok ai object fox.png --model pixal3d --rig --out fox.glb
vok ai speak "Hello from native Vok" --model omnivoice --out hello.wav
```

## Language, web apps, and VokDB

Vok is built in its own self-hosted LLVM language with TypeScript syntax (`.vok` and `.ts`), copy-on-write values, call-site `mut` aliasing checks (`E_BORROW`), cooperative `World` tasks, GPU kernels (`hw/`), live web pages (`.vhtml`), and a built-in database (`VokDB`). To install only the base CLI without the AI engine, run `curl -fsSL https://vok.sh/install | sh`.

```sh
# Static native binary (Linux: ~236 KiB static-pie ELF, zero glibc)
vok init hello && cd hello && vok build --release main.vok -o hello && ./hello

# Live native web app (79 ms stateful reload)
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
| Local LLM serving (RTX 5090, Qwen4-35B-A3B, 4-bit) | 3-run medians (Dec 31): 1-user prose Basalt 0.12.0 **693** vs Vok 0.6.7 (`413efdfd87`) 588 and seppia 0.8.7 528 tok/s; 1-user code Basalt 0.12.0 **965** vs Vok 857; 32 users Vok **3,582** (+5%), Basalt 0.12.0 3,408, seppia 0.8.7 2,183, llama.cpp b13852 1,176 tok/s. 16-chat Qwen3-4B on 4070 TiS: vLLM leads (832 vs 732 tok/s). | [VokBench](https://bench.vok.sh/models/qwen4-35b-a3b) · [`ai/serving.json`](bench/results/ai/serving.json) |
| Static release binary (no glibc) | **236 KiB** stripped static-pie ELF from the `start` template | [`compiler/live.json`](bench/results/compiler/live.json) |
| Live native reload (p50 edit to response) | **79 ms** at 800 lines, 202 ms at 12,500 lines, 908 ms at 100,000 lines | [`compiler/live.json`](bench/results/compiler/live.json) |
| Native compute (LangArena, 50 programs) | Dec 29 total: **37.12 s** Goose, **39.30 s** Vok main (35.0 MiB mean peak RSS), 46.91 s Rust, 46.97 s C | [VokBench](https://bench.vok.sh/languages) · [`compiler/langarena.json`](bench/results/compiler/langarena.json) |
| HTTP server vs nginx & Caddy | Dec 29 plaintext: **667,662** req/s Vok, 533,408 nginx, 70,503 Caddy (Vok led 6 of 8; Caddy led 1 MiB static and gzip) | [VokBench](https://bench.vok.sh/web/http) · [`app/http.json`](bench/results/app/http.json) |
| Cooperative tasks vs Go & Rust (Tokio) | 1M switches: **22.1 ms** Rust/Tokio, **34 ms** Vok, 55 ms Go 1.27.5 (memory/task at 100k: **0.41 KB**, 4.57 KB, 2.61 KB) | [VokBench](https://bench.vok.sh/languages/tasks) · [`runtime/tasks.json`](bench/results/runtime/tasks.json) |
| VokDB (SQL, KV & search) | TPC-H SF10 1.58× DuckDB 2.0.1 time (DuckDB faster, Dec 29); pgbench 16 clients **559** vs PostgreSQL 19.0 363 tps; pipelined SET **969k** vs Valkey 680k / Redis 666k; BM25 typeahead 1.91 ms vs Tantivy **0.270 ms** | [VokBench](https://bench.vok.sh/databases) · [`bench/results/db/`](bench/results/db/) |

## Maturity (`0.y.z`)

Giz Inc. uses Vok every day: GPU inference and the data warehouse of [giz.ai](https://giz.ai), and all of [vok.sh](https://vok.sh) and [bench.vok.sh](https://bench.vok.sh). Syntax, ABI, and library names still change before `1.0` ([Vok in Production](docs/production.md#maturity-and-risk)).

| Subsystem | Status | Packages |
| --- | --- | --- |
| AI inference & GPU kernels | **Daily use (Giz Inc.)** | [`ai`](ai/README.md) · [`hw`](hw/README.md) |
| Compiler, runtime, SDK & CLI | **Daily use (Giz Inc.)** | [`compiler`](compiler/README.md) · [`runtime`](runtime/README.md) · [`sdk`](sdk/README.md) · [`tools`](tools/README.md) |
| VokDB, VokFS, storage & models | **Daily use (Giz Inc.)** | [`db`](db/README.md) · [`fs`](fs/README.md) · [`storage`](storage/README.md) · [`model`](model/README.md) |
| Live web apps & native windows | **Daily use (Giz Inc.)** | [`app`](app/README.md) |
| Browser engine & polyglot VM | **Preview** | [`browser`](browser/README.md) · [`vm`](vm/README.md) |

## Docs and guides

- **AI & hardware:** [Many users on one GPU](docs/guides/many-users.md) · [Muse-Glimmer-1.5-30B on RTX 5090](docs/guides/muse-glimmer.md) · [Local AI on 32 GB VRAM](docs/guides/local-ai-32gb.md) · [Multimodal AI](docs/guides/ai-media.md) · [Coding agent](docs/guides/agent.md) · [Crew of agents](docs/guides/crew.md) · [Hardware](docs/guides/hardware.md)
- **Start & reference:** [Quickstart](docs/quickstart.md) · [Why Vok](docs/why-vok.md) · [Learn](docs/learning.md) · [Reference](docs/reference/README.md) · [Examples](examples/README.md) · [Labs](docs/labs/) · [LangArena (50 programs)](docs/guides/langarena.md) · [Updating from 0.5 to 0.6](docs/guides/update-0-6-0.md)
- **Language, tools & data:** [Language](docs/guides/language.md) · [Command line](docs/guides/command-line.md) · [Build CLIs](docs/guides/cli.md) · [Editors](docs/guides/editors.md) · [Debugging](docs/guides/debugging.md) · [Performance](docs/guides/performance.md) · [Packages](docs/guides/packages.md) · [Formats & protocols](docs/guides/formats-and-protocols.md) · [Docs site to Markdown](docs/guides/scrape.md) · [Desktop & TUI](docs/guides/desktop-and-tui.md) · [VokDB server](docs/guides/vokdb-server.md) · [Data model](docs/guides/model.md) · [Data access](docs/guides/data-access.md) · [JS/Python interop](docs/guides/javascript-python.md) · [C/C++](docs/guides/c-cpp.md)
- **Web apps:** [VokApp](docs/guides/app.md) · [Routing](docs/guides/app-routing.md) · [Forms](docs/guides/app-forms.md) · [Live views](docs/guides/app-live.md) · [Access](docs/guides/app-access.md) · [Deploy](docs/guides/app-deploy.md) · [Design](docs/guides/design.md) · [Content & blog](docs/guides/content.md) · [Social](docs/guides/social.md) · [Auth](docs/guides/auth.md) · [Admission](docs/guides/admission.md)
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

To run models or programs with the newest `main` before its release, follow [Run the newest Vok from source](docs/guides/from-source.md).

## Community and license

[Discussions](https://github.com/vok-sh/vok/discussions) · [Issues](https://github.com/vok-sh/vok/issues) · [Security](SECURITY.md) · [Governance](GOVERNANCE.md) · [Changelog](https://vok.sh/changelog) · Apache-2.0 ([LICENSE](LICENSE), [NOTICE](NOTICE), [REUSE.toml](REUSE.toml))

## Migrating from Gizlang

Gizlang is now **Vok** (`giz` → `vok`, `.giz` → `.vok`, `@giz/*` → `@vok/*`). Run the Vok installer above or `giz upgrade` to keep existing apps, models, and caches. See [What changed](https://vok.sh/renamed).
