<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/vok-logo-dark.svg">
  <img src="docs/images/vok-logo-light.svg" alt="Vok" width="270">
</picture>

**TypeScript syntax compiled through LLVM to ~1.2 MB static native binaries (no glibc), `E_BORROW` without lifetime annotations, and 34 ms stateful live reload.**

[Why Vok](docs/why-vok.md) · [In Production](docs/production.md) · [Docs](docs/README.md) · [Quickstart](docs/quickstart.md) · [Examples](examples/README.md) · [Learn](docs/learning.md) · [llms.txt](llms.txt) · [Discussions](https://github.com/vok-sh/vok/discussions)

[![Apache-2.0 license](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![Install Vok](https://img.shields.io/badge/install-native%20CLI-6361ce)](https://vok.sh/docs/quickstart)

</div>

Vok compiles TypeScript (`.ts`) and Vok (`.vok`) through LLVM to standalone native binaries with its own freestanding C library (`runtime/libc/`), cooperative `World` tasks, live web views (`.vhtml`), an open GPU kernel compiler (CUDA PTX, AMD ROCm, Apple Metal), local LLM/media inference (`ai/`), and an embedded/server database (`db/`). Everything in this repository is **Apache-2.0** and bootstraps from source with no cloud account (`bin/vok bootstrap`).

Start with an unmodified `.ts` file using standard `node:*` and Web APIs, or use `.vok` for explicit `mut` aliasing checks, typed errors (`T throws E`), live web apps, and GPU kernels:

```typescript vok error=E_BORROW
function appendFrom(dst: mut Vec<i64>, src: Vec<i64>): i64 {
    dst.push(src.length);
    return dst.length;
}

function main(): void {
    let items: Vec<i64> = [1, 2, 3];
    console.log(string(appendFrom(items, items))); // E_BORROW: `items` aliased as mut and read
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

Prefer not to pipe to `sh`? Download a signed binary directly with Ed25519 verification ([Quickstart](docs/quickstart.md)) or [build from source](#build-from-source) (`bin/vok bootstrap`).

Start a live native `.vok` web app (`main.vok`, `pages/`, and `vok.json`). The first run fetches the compiler and native tools (on Linux x64, ~100 MiB download, ~320 MiB on disk; check with `vok component list`):

```sh
vok init my-app --template todo && cd my-app
vok live main.vok              # live web app on http://127.0.0.1:8080
vok run main.vok               # run natively (or: vok build --release main.vok -o my-app)
```

Or start a standalone `.vok` CLI project (`vok init hello && cd hello && vok run main.vok`), or compile a standard TypeScript app (runs identically on Node 24, Bun, and `vok`):

```sh
vok init my-ts-app --template todo-ts && cd my-ts-app
vok live app.ts
```

Or run a language model locally behind an OpenAI- and Anthropic-compatible API and web console:

```sh
vok serve qwen3.5-0.8b
```

Using a coding agent? Point it at [`llms.txt`](llms.txt) (1-page cheat sheet for `.ts` + `node:*` APIs and Vok differences).

Open `http://127.0.0.1:8080` in two tabs and edit a todo: the other tab updates at once ([Todo lab](docs/labs/todo-app.md)).
For a complete open-source sample application, see [vok-sh/vokbench](https://github.com/vok-sh/vokbench) (the native CLI and live web leaderboard behind [bench.vok.sh](https://bench.vok.sh)).

## Benchmarks

Every row below matches its recorded result in [`bench/results/`](bench/results/), including rows where another tool wins. Reproduce locally with `bin/vok bench` ([Benchmarks](docs/operations/benchmarks.md)).

| Area | Measured on the same machine | Source |
| --- | --- | --- |
| Native compute (LangArena, 50 programs) | **Vok 90.7**, Rust 90.6, C 90.2 (higher is better) | [`compiler/langarena.json`](bench/results/compiler/langarena.json) |
| Live native reload (p50 edit to response) | **34 ms** at 800 lines, 141 ms at 12,500 lines, 737 ms at 100,000 lines; **1.86 s** production deploy | [`compiler/live.json`](bench/results/compiler/live.json) |
| Server-rendered thread page (1 CPU) | **5,501 req/s** vs Next.js 16's 217 req/s (**25×**); 13.8 KB vs 99.7 KB HTML | [`app/app.json`](bench/results/app/app.json) |
| HTTP server vs nginx | **94–99%** of nginx on plaintext, `304`, reverse proxy; ahead on TLS 1.3; **behind** on static files (45–81%) and gzip (31%) | [`app/http.json`](bench/results/app/http.json) |
| Cooperative tasks vs Go 1.22 | 1M switches: **30 ms** vs Go's 72 ms; memory at 100K tasks: 4.6 KB vs Go's **2.5 KB** | [`runtime/tasks.json`](bench/results/runtime/tasks.json) |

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
| Build a native program | [Language guide](docs/guides/language.md) · [Command line](docs/guides/command-line.md) · [Editors](docs/guides/editors.md) · [Debugging](docs/guides/debugging.md) · [Packages](docs/guides/packages.md) · [Performance](docs/guides/performance.md) |
| Build a web application | [VokApp guide](docs/guides/app.md) · [Routing](docs/guides/app-routing.md) · [Forms](docs/guides/app-forms.md) · [Live views](docs/guides/app-live.md) · [Access](docs/guides/app-access.md) · [Deploy](docs/guides/app-deploy.md) · [Design screens](docs/guides/design.md) · [Accounts and sign-in](docs/guides/auth.md) · [VHTML reference](docs/reference/vhtml.md) |
| Model and access application data | [Model your data](docs/guides/model.md) · [Data access](docs/guides/data-access.md) |
| Run and operate the VokDB server | [VokDB server guide](docs/guides/vokdb-server.md) |
| Use GPUs, sensors, and freestanding targets | [Hardware](docs/guides/hardware.md) · [Freestanding CPUs](docs/guides/hardware.md#freestanding-cpus) |
| Use JavaScript, Python, C or C++ | [Language interop](docs/guides/javascript-python.md) · [C and C++](docs/guides/c-cpp.md) |
| Run language models or browse docs on vok.sh | [Vok Inference](https://vok.sh/inference) · [VokCloud docs](https://vok.sh/docs) |
| Browse examples or a complete sample app | [Examples](examples/README.md) · [Labs](docs/labs/) · [vok-sh/vokbench](https://github.com/vok-sh/vokbench) |

Exact rules live in the [Reference](docs/reference/README.md); implementation details in
[Platform architecture](docs/internals/platform.md), [Repository structure](docs/internals/repository.md) and
[Internals](docs/README.md#internals).

## What is included

Everything in this repository is Apache-2.0 and builds and runs with no external runtime or cloud account.

| Area | Packages | Provides |
| --- | --- | --- |
| Language and runtime | [`compiler`](compiler/README.md) · [`runtime`](runtime/README.md) · [`sdk`](sdk/README.md) | Native LLVM compilation, fixed-width values, `T throws E` typed errors, tasks, effects, freestanding C library and live code updates |
| Development tools | [`tools`](tools/README.md) | `vok init`, `run`, `live`, `check`, `test`, `fmt`, `build`, `structure`, profiler, DWARF/DAP debugger, LSP and release packaging |
| AI inference | [`ai`](ai/README.md) | Local LLM serving (`vok llm serve`, OpenAI/Anthropic/MCP APIs), diffusion image/video/audio/3D inference, agent harness and ML utilities |
| Database, FS and storage | [`db`](db/README.md) · [`fs`](fs/README.md) · [`storage`](storage/) · [`model`](model/README.md) | VokDB (PostgreSQL 16 wire protocol, MVCC, SIMD columnar SQL), VokFS, object/block storage, typed schemas and row/field policies |
| VokApp and browser | [`app`](app/README.md) · [`browser`](browser/README.md) | `.vhtml` server-rendered pages, typed routes, forms, actions, passkey/OAuth authentication, live views, terminal and window front ends, and HTML5/CSS engine |
| VokHW | [`hw`](hw/README.md) | Cross-vendor CPU/GPU discovery, GPU kernel compiler and driver loader (CUDA PTX, AMD ROCm, Apple Metal), video codecs and hardware telemetry |
| Polyglot VM | [`vm`](vm/README.md) | JavaScript/TypeScript, Python 3 (`libvokpython`), WebAssembly SIMD, Lua 5.1 and Node-API (`libvoknapi`) coroutine bridges |

Prebuilt modular binaries for all targets are distributed from [vok.sh/packages](https://vok.sh/packages).

## Build from source

Read [the contributor guide](CONTRIBUTING.md#build-and-test) for prerequisites, bootstrap, formatting and test commands.
The shortest source checkout loop is:

```sh
# Ubuntu 24.04 / Debian 12+ prerequisites:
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

This repository is [Apache-2.0](LICENSE) — including `ai/`, `db/`, `fs/`, and `storage/`, with no license keys or GPU limits. Check [NOTICE](NOTICE) and [REUSE.toml](REUSE.toml) for third-party terms.

## Migrating from Gizlang

Gizlang is now **Vok**: `giz` → `vok`, `.giz` → `.vok`, `@giz/*` → `@vok/*`, and `gizstack.com` → [vok.sh](https://vok.sh).
To upgrade an existing `~/.giz` install and keep your apps, models, and caches, run the Vok installer (`curl -fsSL https://vok.sh/install | sh` on Linux/macOS, or `irm https://vok.sh/install.ps1 | iex` on Windows), or `giz upgrade`. See [What changed](https://vok.sh/renamed).
