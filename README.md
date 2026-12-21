<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/vok-logo-dark.svg">
  <img src="docs/images/vok-logo-light.svg" alt="Vok" width="270">
</picture>

**TypeScript syntax compiled through LLVM to sub-megabyte static native binaries (no glibc, no VM), CoW values with `mut` aliasing checks (`E_BORROW`), and 34 ms stateful live reload.**

[Why Vok](docs/why-vok.md) · [In Production](docs/production.md) · [Docs](docs/README.md) · [Quickstart](docs/quickstart.md) · [Examples](examples/README.md) · [Learn](docs/learning.md) · [llms.txt](llms.txt) · [Discussions](https://github.com/vok-sh/vok/discussions)

[![Apache-2.0 license](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![Install Vok](https://img.shields.io/badge/install-native%20CLI-6361ce)](https://vok.sh/docs/quickstart)

</div>

Vok compiles TypeScript (`.ts`) and Vok (`.vok`) through LLVM to standalone native binaries with its own freestanding C library (`runtime/libc/`), cooperative `World` tasks, and stateful live web reload (`.vhtml`). The same **Apache-2.0** repository also includes modular packages for GPU kernels (`hw/`), local LLM/media inference (`ai/`), and a PostgreSQL-wire database (`db/`), all bootstrapping from source with no cloud account (`bin/vok bootstrap`). Three optional commercial add-on packages in the registry (`@vok/compute`, `@vok/desk`, `@vok/license`) use `LicenseRef-Vok`; they are hidden by default in `vok component list` and appear under `vok component list --all` in release installs (a source checkout holds only the Apache-2.0 components).

Values (`type`, `string`, `bytes`, `Vec<T>`) are copy-on-write with zero GC pauses and call-site `mut` aliasing rejection (`E_BORROW`), while opt-in `class` (`Ref<T>`) handles shared mutable graphs in a thread-isolated per-World GC:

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

## Quick start

Install the `vok` CLI (Linux x86-64 and ARM64, macOS Apple silicon and Intel, Windows x64; no Python, no account):

```sh
# Linux / macOS
curl -fsSL https://vok.sh/install | sh
# Windows (PowerShell)
irm https://vok.sh/install.ps1 | iex
```

Prefer not to pipe to `sh`? Download a release archive directly and verify its **Ed25519 signature** ([Quickstart](docs/quickstart.md#1-install), pinned public key in [SECURITY.md](SECURITY.md#release-signing-key)), or [build from source](#build-from-source) (`bin/vok bootstrap`).

### 1. Build and verify a static native binary

The first run fetches the compiler and native tools (on Linux x64, ~100 MiB download, ~347 MiB on disk; check with `vok component list`). Cold first builds take ~5–15 s while compiling and caching SDK units; subsequent builds finish in ~1 s:

```sh
vok init hello && cd hello
vok run main.vok
vok build --release main.vok -o hello
file hello && ls -lh hello   # Linux: static-pie ELF, no glibc dependency
```

Pure-SDK Linux binaries link statically against `runtime/libc/` (no `glibc` dependency; CUDA/ROCm GPU drivers still require `glibc`).

### 2. Start a live native web app (`vok live`)

```sh
vok init my-app --template todo && cd my-app
vok live main.vok              # live web app on http://127.0.0.1:8080 (reloads in ~34 ms, keeps state)
```

Open `http://127.0.0.1:8080` in two tabs and edit a todo: the other tab updates at once.
Or start with the TypeScript template (`vok init my-ts-app --template todo-ts && cd my-ts-app && vok live app.ts`, walked through in the [Todo lab](docs/labs/todo-app.md)).

**Coming from TypeScript / Node / Next.js?**
- **`.ts` vs `.vok` (and `.vhtml`):**
  - **`.vok`** → compiled natively through LLVM (static native binary) with `mut` aliasing checks (`E_BORROW`), `T throws E`, and GPU kernels.
  - **`.ts` (with `"vok"` in `package.json`, no npm imports)** → compiled natively through LLVM (static native binary); use `node:*` / Web APIs ([TypeScript differences](docs/reference/typescript.md)).
  - **`.ts` importing third-party npm packages** → runs in-process via `@vok/vm` (**Preview**).
  - **`.vhtml` live pages** → work in **both** native `.vok` (`--template todo`) and TypeScript (`--template todo-ts`) projects: server-rendered and patched over one WebSocket (`/_s`) with zero React hydration (use `data-own`, Web Components, or Wasm for client islands).
- **Databases:** SQLite out of the box, PostgreSQL, or embedded/server VokDB (`vok db`).

### 3. Run local LLM inference or VokDB

```sh
vok serve qwen3.5-0.8b                      # local LLM over OpenAI / Anthropic / MCP API + /monitor (no Python, no license key)
vok db serve --port 5432 --kv-port 6379     # VokDB PostgreSQL-16-wire + columnar SQL + Redis-KV server
```

Using a coding agent? Point it at [`llms.txt`](llms.txt) (2 KB cheat sheet) or [vok.sh/llms-compact.txt](https://vok.sh/llms-compact.txt) (4 KB compact API spec; full docs at [vok.sh/llms.txt](https://vok.sh/llms.txt)).
For a complete open-source sample app, see [vok-sh/vokbench](https://github.com/vok-sh/vokbench) ([bench.vok.sh](https://bench.vok.sh)).

## Benchmarks

Every row below matches its recorded result in [`bench/results/`](bench/results/) or [VokBench](https://bench.vok.sh), including rows where another tool wins. Reproduce runnable suites locally with `bin/vok bench` ([Benchmarks](docs/operations/benchmarks.md)).

| Area | Measured result & condition | Source |
| --- | --- | --- |
| Static release binary (no glibc) | **984 KiB** stripped static-pie ELF (`examples/start/main.vok`) | [`compiler/live.json`](bench/results/compiler/live.json) |
| Live native reload (p50 edit to response) | **34 ms** at 800 lines, 141 ms at 12,500 lines, 737 ms at 100,000 lines; **1.86 s** production deploy | [`compiler/live.json`](bench/results/compiler/live.json) |
| Native compute (LangArena, 50 programs) | Vok 90.7 vs Rust 90.6 — parity within noise (local Vok-vs-Rust run projected onto the 2026-10-05 board; not an official board ranking) | [`compiler/langarena.json`](bench/results/compiler/langarena.json) |
| HTTP server vs nginx | **94–99%** of nginx on plaintext, `304`, reverse proxy; **behind** on static files (45–81%) and gzip (31%) | [`app/http.json`](bench/results/app/http.json) |
| Cooperative tasks vs Go 1.22 | 1M switches: **30 ms** vs Go's 72 ms; memory at 100K tasks: 4.6 KB vs Go's **2.5 KB** | [`runtime/tasks.json`](bench/results/runtime/tasks.json) |
| Local LLM serving | RTX 5090, Qwen4-35B-A3B NV4 (4-bit W4A4 vs BF16, lossless DFlash 2 drafting): **439.1 tok/s** solo, **9,170 tok/s** at 32 concurrent JSONL requests; 16-chat Qwen3-4B on 4070 TiS: vLLM leads (832 vs 732 tok/s) | [VokBench](https://bench.vok.sh) · [`ai/serving.json`](bench/results/ai/serving.json) |

## Maturity (Developer Preview `0.y.z`)

Giz Inc. runs [giz.ai](https://giz.ai) on Vok every day (17-GPU inference fleet, 85M+-row VokDB warehouse, game servers, [vok.sh](https://vok.sh)). Syntax, ABI, and library names still change before `1.0` ([Vok in Production](docs/production.md#maturity-and-risk)).

| Subsystem | Status | Notes |
| --- | --- | --- |
| Compiler, LLVM codegen, runtime, SDK (`compiler/`, `runtime/`, `sdk/`) | **In daily production use** | Two-stage self-hosted LLVM bootstrap; pin exact `0.y.z` versions in CI |
| GPU kernels, local LLM & media inference (`hw/`, `ai/`) | **In daily production use** | NVIDIA Ampere/Ada/Blackwell in production; AMD ROCm and Apple Metal supported |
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
| Build a native program | [Language guide](docs/guides/language.md) · [Command line](docs/guides/command-line.md) · [Declarative CLIs](docs/guides/cli.md) · [Editors](docs/guides/editors.md) · [Debugging](docs/guides/debugging.md) · [Packages](docs/guides/packages.md) · [Performance](docs/guides/performance.md) |
| Build a web application | [VokApp guide](docs/guides/app.md) · [Routing](docs/guides/app-routing.md) · [Forms](docs/guides/app-forms.md) · [Live views](docs/guides/app-live.md) · [Access](docs/guides/app-access.md) · [Deploy](docs/guides/app-deploy.md) · [Design screens](docs/guides/design.md) · [Accounts and sign-in](docs/guides/auth.md) · [VHTML reference](docs/reference/vhtml.md) |
| Run apps as native GUI windows or terminal TUIs | [Desktop windows and terminal UIs](docs/guides/desktop-and-tui.md) |
| Use built-in PDF, XLSX, glTF, QUIC, WebRTC, and codecs | [Formats and protocols](docs/guides/formats-and-protocols.md) · [`vok codec`](docs/guides/command-line.md#generate-json-codecs) |
| Model and access application data | [Model your data](docs/guides/model.md) · [Data access](docs/guides/data-access.md) |
| Run and operate the VokDB server | [VokDB server guide](docs/guides/vokdb-server.md) |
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
| Polyglot VM | [`vm`](vm/README.md) | JavaScript/TypeScript, Python 3 (`libvokpython`), WebAssembly SIMD, Lua 5.1 and Node-API (`libvoknapi`) coroutine bridges |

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

The [bootstrap verification guide](bootstrap/README.md) covers both LLVM IR seeds, shallow clones
and the byte comparison of successive compiler builds.
This checks convergence. The initial seed and host toolchain remain trusted inputs.

The [documentation contract](docs/DOCUMENTATION.md) gives every fact one owner: user tasks in `docs/guides`, exact
contracts in `docs/reference`, implementation in `docs/internals`, measured results in `docs/operations`, and
walkthroughs in `docs/labs`.

## Community and license

Ask questions in [Discussions](https://github.com/vok-sh/vok/discussions), report bugs in
[Issues](https://github.com/vok-sh/vok/issues), and report vulnerabilities using [SECURITY.md](SECURITY.md), never
in a public issue. See [CONTRIBUTING.md](CONTRIBUTING.md) before sending a change, [GOVERNANCE.md](GOVERNANCE.md) for
who decides and how releases are made, and the [changelog](https://vok.sh/changelog) for release notes.

This repository is [Apache-2.0](LICENSE) — including `ai/`, `db/`, `fs/`, and `storage/`, with no license keys or GPU limits. Three optional commercial add-on packages in the release registry (`@vok/compute`, `@vok/desk`, `@vok/license`) carry `LicenseRef-Vok` and are hidden by default in `vok component list` (pass `--all` on a release install to view them; a source checkout only carries Apache-2.0 components). Check [NOTICE](NOTICE) and [REUSE.toml](REUSE.toml) for third-party terms.

## Migrating from Gizlang

Gizlang is now **Vok**: `giz` → `vok`, `.giz` → `.vok`, and `@giz/*` → `@vok/*` ([vok.sh](https://vok.sh)).
To upgrade an existing `~/.giz` install and keep your apps, models, and caches, run the Vok installer (`curl -fsSL https://vok.sh/install | sh` on Linux/macOS, or `irm https://vok.sh/install.ps1 | iex` on Windows), or `giz upgrade`. See [What changed](https://vok.sh/renamed).
