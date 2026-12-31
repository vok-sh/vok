---
language:
- en
- zh
- multilingual
license: mit
license_link: LICENSE
base_model: deepseek-ai/DeepSeek-V4.1-Flash-1214
base_model_relation: quantized
pipeline_tag: text-generation
tags:
- vok
- deepseek
- moe
- quantized
- fp4
- safetensors
- text-generation
- openai-compatible
- anthropic-compatible
- mcp
---

# DeepSeek-V4.1-Flash-1214-Vok

A very large text chat model for [Vok](https://github.com/vok-sh/vok), a local AI engine, ready to run on one GPU and a lot of system RAM. Converted from [`deepseek-ai/DeepSeek-V4.1-Flash-1214`](https://huggingface.co/deepseek-ai/DeepSeek-V4.1-Flash-1214) with all of its experts, most of them in 2 bits. It does not read pictures.

<!-- vokbench -->
**Run it:** `vok serve vok-sh/DeepSeek-V4.1-Flash-1214-Vok` · **Needs:** a 32 GB GPU and 249 GiB of RAM (the one set-up we measured) · [Will it run on my GPU?](#supported-hardware--os)

**[Speed on your GPU: VokBench](https://bench.vok.sh/models/deepseek-v4.1-flash-1214)**: RTX 5090 [51.1](https://bench.vok.sh/runs/run-01a275195e38d84024cc) tokens per second for one chat (2026-12-14)

<!-- /vokbench -->

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/DeepSeek-V4.1-Flash-1214-Vok/tree/fp4) (`main`, identical weights; branch name denotes the Vok package layout while precision varies by tensor). Run with `vok serve vok-sh/DeepSeek-V4.1-Flash-1214-Vok`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **356.9 GB** (`332.4 GiB`) — two required top-level safetensors (`150.1 GB` + `202.8 GB` = `352.9 GB`) + `4.0 GB` optional draft weights + tokenizer/configs |
| **VRAM / System RAM** | Verified on **1× 32 GB RTX 5090 + 249 GiB RAM** (GPU + host-RAM tiered); minimum RAM floor not yet measured; fast NVMe SSD recommended |
| **Quantization** | Mixed precision: 2-bit routed experts (all 384 experts/layer), FP4 selected backbone tensors, FP8 output head |
| **Drafter** (guesses tokens ahead, the model checks them) | Optional `4.0 GB` draft weights included; keep **disabled (`--drafts 0`)** for tiered serving |
| **Modality / omissions** | **Text-only** — vision encoder omitted |
| **Minimum runtime** | **`vok >= 0.4.6`** (minimum compatible: `0.3.6`) |
| **License** | Weights: **MIT** ([`LICENSE`](LICENSE)) · Runtime (`vok` + `@vok/llm`): **Apache-2.0** |

## Quick Start

### 1. Install or Upgrade `vok`

```sh
# Linux (x86-64, ARM64) & macOS (Apple Silicon, Intel)
curl -fsSL https://vok.sh/install | sh -s -- --profile ai
```

```powershell
# Windows x64 (PowerShell)
$env:VOK_INSTALL_PROFILE='ai'; irm https://vok.sh/install.ps1 | iex
```

Existing installations: run `vok upgrade && vok component upgrade --yes` and verify `vok --version` (`>= 0.4.6`). Offline SHA-256-verified release archives are published at [vok.sh/packages](https://vok.sh/packages) (with `SHA256SUMS` mirrored at [GitHub Releases](https://github.com/vok-sh/vok/releases/latest)).

### 2. Start Serving

| Workload | Command | Notes |
| --- | --- | --- |
| **Single interactive session** | `vok serve vok-sh/DeepSeek-V4.1-Flash-1214-Vok --context 16384 --slots 1 --rows 1024 --kv 8 --no-vision --drafts 0` | One RTX 5090 + 249 GiB RAM |
| **Concurrent batch serving** | `vok serve vok-sh/DeepSeek-V4.1-Flash-1214-Vok --context 16384 --slots 32 --rows 2048 --kv 8 --no-vision --drafts 0` | Up to 32 requests at the same time |

Leave speculative decoding off (`--drafts 0`) in tiered mode: drafts read more experts from RAM and made chat [slower](https://bench.vok.sh/runs/run-01a275149e1faba9788d). Pre-download without serving via `vok pull vok-sh/DeepSeek-V4.1-Flash-1214-Vok`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/DeepSeek-V4.1-Flash-1214-Vok","messages":[{"role":"user","content":"Hello"}],"temperature":0,"max_tokens":256}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`, configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

## Supported Hardware & OS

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

## Benchmarks

<!-- speed -->
| GPU | One chat, prose | One chat, code | Measured |
| --- | ---: | ---: | --- |
| RTX 5090 | [51.1](https://bench.vok.sh/runs/run-01a275195e38d84024cc) | [53.5](https://bench.vok.sh/runs/run-01a275195e39cc66738a) | 2026-12-14 |

Tokens per second for one request: the newest [VokBench](https://bench.vok.sh/models/deepseek-v4.1-flash-1214) run of each GPU on 2026-12-31. Each number opens its run.

Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

The machine was one RTX 5090 (32 GB) with 249 GiB of RAM, `--slots 1 --rows 1024 --context 16384 --kv 8 --drafts 0`. The experts stay in RAM, so its speed decides much here.

## Precision, Quality & Limitations

- **Mixed-precision quantization:** Retains all 384 routed experts per layer at 2-bit precision, with FP4 selected backbone weights and an FP8 output head so the checkpoint streams over PCIe from host RAM onto a single 32 GB GPU.
- **Quality status:** Passed arithmetic, strict JSON schema, and needle retrieval spot checks. Generated code was not executed, and no formal perplexity or MMLU/HumanEval delta against the upstream checkpoint has been published yet.
- **Limitations:** Text-only (vision encoder omitted); minimum system RAM floor below 249 GiB is unmeasured; speculative drafting hurts throughput in PCIe-tiered mode (`--drafts 0` recommended).

## Files, Provenance & Verification

Full file list and SHA-256 digests live in [`SHA256SUMS.txt`](SHA256SUMS.txt) (`sha256sum -c SHA256SUMS.txt`).

| Component | Size | Role & Source |
| --- | ---: | --- |
| Top-level safetensors (2 required files) | 352.9 GB (`150.1 GB` + `202.8 GB`) | Mixed-precision 2-bit routed experts, FP4 backbone, FP8 head — converted from [`deepseek-ai/DeepSeek-V4.1-Flash-1214@8108c1f4`](https://huggingface.co/deepseek-ai/DeepSeek-V4.1-Flash-1214/tree/8108c1f477ea07125394e8be834696f6f9b13cfe) |
| Optional draft weights | 4.0 GB | Speculative draft weights (keep `--drafts 0` for tiered serving) |
| Tokenizer, chat template, configs, `LICENSE` | < 20 MB | From the same upstream revision (original shard hashes were only partially recorded) |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by DeepSeek. Weights retain DeepSeek's [MIT License](LICENSE); the Vok toolchain and `@vok/llm` are Apache-2.0. Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/DeepSeek-V4.1-Flash-1214-Vok/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{vok2026deepseekv41flash,
  title        = {DeepSeek-V4.1-Flash-1214-Vok: Mixed-Precision Vok Weights for Single-GPU Tiered Serving},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/DeepSeek-V4.1-Flash-1214-Vok}},
  note         = {Converted from deepseek-ai/DeepSeek-V4.1-Flash-1214 at 8108c1f4 (MIT)}
}
```
