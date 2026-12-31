---
language:
- en
- fr
- de
- es
- it
- pt
- zh
- ja
- ko
- multilingual
license: other
license_name: mistral-5-ecosystem-open-weight-license
license_link: LICENSE.md
base_model: mistralai/NemoChonk-Nano-95B-A7B-Preview
base_model_relation: quantized
pipeline_tag: text-generation
tags:
- vok
- mistral5
- nemochonk
- moe
- mxfp4
- fp8
- mtp
- quantized
- fp4
- safetensors
- text-generation
- openai-compatible
- anthropic-compatible
- mcp
---

# NemoChonk-Nano-95B-A7B-Vok

Pre-converted **text-only** Vok package of Mistral's 95B total / 7B active hybrid Mistral 5 architecture ([`mistralai/NemoChonk-Nano-95B-A7B-Preview`](https://huggingface.co/mistralai/NemoChonk-Nano-95B-A7B-Preview)): 72 layers combining 32 Gated DeltaProduct (GDP, Householder order 3) recurrent layers, 8 Sparse NOPE MQA (SDSA, FP8 indexer) attention layers, 4 dense FFN layers, 28 shortcut 512-expert MXFP4 MoE layers (10 active routed experts + 1 shared expert), 3-stream Wide Residual connections, and a native Multi-Token Prediction (MTP, depth 3) layer.

<!-- vokbench -->
**Run it:** `vok serve vok-sh/NemoChonk-Nano-95B-A7B-Vok` · **[Will it run on my GPU? Very likely.](#supported-hardware--os)**

**[Speed on your GPU: VokBench](https://bench.vok.sh/models/nemochonk-nano-95b-a7b-preview)**: RTX 5090 [126.9](https://bench.vok.sh/runs/lab-nemo-5090-20261223-vok-solo-prose) tokens per second for one chat (Vok 0.4.16, 2026-12-23)

<!-- /vokbench -->

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/NemoChonk-Nano-95B-A7B-Vok/tree/fp4) (`main`, identical weights). Run with `vok serve vok-sh/NemoChonk-Nano-95B-A7B-Vok`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: vok` in `config.json`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **55.64 GB** (`51.82 GiB`) — `55.63 GB` `model.safetensors` + `10.62 MB` tokenizer, configs, and license |
| **VRAM / System RAM** | Verified on **1× 32 GB RTX 5090 + 64 GB+ RAM** (automatic VRAM + pinned host-RAM tiered MoE: `240/512` hot experts/layer in VRAM + `45.7 GiB` pinned RAM, `31.0 GiB` peak VRAM at 32 slots); fits fully resident in VRAM on 64 GB+ / 96 GB GPUs or 2× 32 GB GPUs |
| **Quantization** | Native MXFP4 packed routed experts (all 512 experts/layer retained); FP8 (`E4M3`, block-32 `UE8M0` scales) dense/attention/GDP projections, shared experts, and output head |
| **Speculative drafter** | Built-in native MTP layer (`depth: 3`, enabled by default; disable with `--drafts 0`) |
| **Modality / omissions** | **Text-only** — vision encoder weights omitted (chat template and Tekken tokenizer included) |
| **Minimum runtime** | **`vok >= 0.4.15`** (open source, Apache-2.0) |
| **License** | Weights: **Mistral 5 Ecosystem Open-Weight License** ([`LICENSE.md`](LICENSE.md)) · Runtime (`vok` + `@vok/llm`): **Apache-2.0** |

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

Existing installations: run `vok upgrade && vok component upgrade --yes` and verify `vok --version` (`>= 0.4.15`). Offline SHA-256-verified release archives are published at [vok.sh/packages](https://vok.sh/packages) (with `SHA256SUMS` mirrored at [GitHub Releases](https://github.com/vok-sh/vok/releases/latest)).

### 2. Start Serving

| Workload | Command | Notes |
| --- | --- | --- |
| **Multi-user tiered (1× 32 GB GPU)** | `vok serve nemochonk=vok-sh/NemoChonk-Nano-95B-A7B-Vok --port 8000 --slots 32 --context 32768 --kv 8` | Verified on 1× RTX 5090 + pinned host RAM (`240/512` hot experts/layer, `141,264` shared KV8 positions, MTP enabled) |
| **Single interactive session** | `vok serve nemochonk=vok-sh/NemoChonk-Nano-95B-A7B-Vok --port 8000 --slots 1 --context 32768 --kv 8` | Maximum hot VRAM expert residency for single-stream latency |
| **Multi-GPU resident (2× 32 GB+)** | `vok serve nemochonk=vok-sh/NemoChonk-Nano-95B-A7B-Vok --device gpu:0,1 --port 8000 --slots 32 --context 32768 --kv 8` | Keeps all 512 routed experts resident in GPU VRAM without PCIe streaming |

*Flags:* `nemochonk=` assigns a short request alias (omit it to query `"model":"vok-sh/NemoChonk-Nano-95B-A7B-Vok"` directly). Slots share one paged KV pool (`--context` is a per-request cap, not a per-slot reservation). Pre-download without serving via `vok pull vok-sh/NemoChonk-Nano-95B-A7B-Vok`, or chat in the terminal via `vok chat vok-sh/NemoChonk-Nano-95B-A7B-Vok`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"nemochonk","messages":[{"role":"user","content":"Write a concise binary search in Rust with edge-case checks."}],"temperature":0,"max_tokens":384}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`, configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

## Supported Hardware & OS

<!-- hardware -->
**It very likely runs on your GPU.** Vok ran, with at least one model, on these: **measured by us** RTX 5090, RTX 4090, RTX 4060 Laptop, RTX PRO 6000, H100, Strix Halo and M5 Pro; **in our daily use** RTX 3090, RTX 4070 Ti SUPER and RTX 4080; **reported by users** RTX 5080, RTX 5060 Ti, RTX 3080 Ti, RTX 3060, GTX 1080 Ti, A10, DGX Spark, RX 9070 XT, RX 6800 and M4 Pro. **The others below are untested by us.** The same GPU code serves them, so please try yours. [VokBench](https://bench.vok.sh/llm) shows the recorded runs.

- **NVIDIA:** RTX 50 (RTX 5090, 5080, 5070 Ti, 5070, 5060 Ti), RTX 40 (RTX 4090, 4080, 4070, 4060), RTX 30 (RTX 3090, 3080, 3070, 3060), RTX 20, GTX 16 and GTX 10 (GTX 1080 Ti), RTX PRO 6000, DGX Spark, A100, H100, H200, B200
- **AMD:** RX 9000 (RX 9070 XT), RX 7000 (RX 7900 XTX), RX 6000 (RX 6800), Strix Halo, Instinct MI300X
- **Apple:** M1 to M5, also Pro, Max and Ultra (M3 Max, M4 Pro)

Vok runs on Linux, Windows x64 and macOS. Use a recent driver (AMD: ROCm on Linux, the HIP SDK on Windows). `vok llm devices` shows the GPUs that Vok sees. The memory of your card decides which model fits; RTX 20, GTX and RX 6000 cards are slower. With no GPU, most models run on the CPU.

**It does not work?** [Open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with the output of `vok doctor` and `vok llm devices`. We want to fix it.

**Not yet:** Intel Arc ([follow the issue](https://github.com/vok-sh/vok/issues/14)) and Windows on ARM. Alpine Linux and Intel Macs use the CPU only.

<!-- /hardware -->

## Benchmarks

<!-- speed -->
| GPU | One chat, prose | One chat, code | Measured |
| --- | ---: | ---: | --- |
| RTX 5090 | [126.9](https://bench.vok.sh/runs/lab-nemo-5090-20261223-vok-solo-prose) | [126.2](https://bench.vok.sh/runs/lab-nemo-5090-20261223-vok-solo-code) | Vok 0.4.16, 2026-12-23 |

Tokens per second for one request: the newest [VokBench](https://bench.vok.sh/models/nemochonk-nano-95b-a7b-preview) run of each GPU on 2026-12-31. Each number opens its run, with the command, the version and the machine.

Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

[![Vok speed on each GPU, from verified VokBench runs](https://vok.sh/vokbench/nemochonk-nano-95b-a7b-preview.svg)](https://bench.vok.sh/models/nemochonk-nano-95b-a7b-preview)

The RTX 5090 (32 GB) keeps a part of the experts in RAM.

## Precision, Quality & Limitations

- **Quantization mechanics:** Preserves the upstream FP8 (`E4M3`, block-32 `UE8M0` scales) precision on dense FFN, attention, GDP recurrent, shared expert, and output head projections, while packing all 512 routed MoE experts per layer in native MXFP4 (`PackMxfp4RoutedExperts: true`). GDP recurrent states stay in full FP32; SDSA KV caches run in FP8 (`--kv 8`, with FP16 indexer keys).
- **Quality status:** Passed exact arithmetic (`17 * 23 + 91 = 482`), strict JSON schema (`count = 42`), and long-context needle-in-a-haystack (`ALPHA-QUARTZ-88`) functional checks on the tiered RTX 5090 configuration. No formal perplexity or MMLU/SWE-bench delta against the upstream checkpoint has been published yet.
- **Limitations:**
  - **Text-only:** Vision encoder weights are omitted from this package.
  - **Host RAM & PCIe requirement on 32 GB GPUs:** Single-GPU 32 GB tiered serving pins `45.7 GiB` of host RAM for 1-way H2D cold-expert streaming (64 GB+ system RAM and PCIe Gen4/Gen5 recommended). Systems with less than 64 GB host RAM should use a 64 GB+/96 GB GPU or multi-GPU sharding (`--device gpu:0,1`).
  - **Cold startup:** Loading 55.6 GB into VRAM + pinned RAM and warming GPU kernels takes ~50 s on RTX 5090.

## Files, Provenance & Verification

Full file list and SHA-256 digests live in [`SHA256SUMS.txt`](SHA256SUMS.txt) (`sha256sum -c SHA256SUMS.txt`).

| File | Size (decimal) | Role & Pinned Upstream Source |
| --- | ---: | --- |
| `model.safetensors` | 55.63 GB | MXFP4 routed experts + FP8 dense/mixer/head + native MTP, text-only — converted from [`mistralai/NemoChonk-Nano-95B-A7B-Preview@001e8a39`](https://huggingface.co/mistralai/NemoChonk-Nano-95B-A7B-Preview/tree/001e8a39c5a0559a4da5683056bcc5547f0a2a18) |
| `tokenizer.json` | 10.62 MB | Tekken tokenizer converted to Hugging Face JSON format from the same revision |
| `config.json`, `tokenizer_config.json`, `LICENSE.md`, `SHA256SUMS.txt` | < 10 KB | Normalized Mistral 5 config, tokenizer config, upstream license, and checksums |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` inference plugin live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc. with no additional training; does not imply endorsement by Mistral. Weights retain Mistral's [Mistral 5 Ecosystem Open-Weight License](LICENSE.md) (see also the [original model card](https://huggingface.co/mistralai/NemoChonk-Nano-95B-A7B-Preview)); the Vok toolchain and `@vok/llm` are Apache-2.0. Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/NemoChonk-Nano-95B-A7B-Vok/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{vok2026nemochonk95b,
  title        = {NemoChonk-Nano-95B-A7B-Vok: MXFP4/FP8 Hybrid Weights with Native MTP for Vok},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/NemoChonk-Nano-95B-A7B-Vok}},
  note         = {Converted from mistralai/NemoChonk-Nano-95B-A7B-Preview at 001e8a39 (Mistral 5 Ecosystem Open-Weight License)}
}
```
