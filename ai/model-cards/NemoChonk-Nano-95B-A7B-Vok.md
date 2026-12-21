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

## Benchmarks

Self-reported VokBench `suite-v1` full suite on **Vok `0.4.15`** serving this package on a single **RTX 5090 (32 GB)** with automatic VRAM + pinned host-RAM MoE tiering (`240/512` hot experts/layer in VRAM, `45,696 MiB` pinned RAM, 1-way PCIe H2D cold-expert streaming), `--slots 32 --context 32768 --kv 8`, and native MTP enabled. All 3 correctness gates passed (`arithmetic`, `json-schema`, `niah`) with zero request errors on a warm server (`50 s` cold boot + warmup excluded).

### Full Suite (`--slots 32 --context 32768 --kv 8`, 1× RTX 5090 + Pinned RAM)

| Workload | Input tokens | Output tokens | TTFT (mean / p50) | Throughput | Peak / Notes |
| --- | ---: | ---: | ---: | ---: | --- |
| `solo-conv` | 68 | 384 | 275 ms | **105.2 tok/s** | 3.92 s wall, 264 W |
| `solo-prose` | 57 | 384 | 221 ms | **127.6 tok/s** | 3.22 s wall, 301 W |
| `solo-code` | 54 | 384 | 218 ms | **123.7 tok/s** | 3.31 s wall, 291 W |
| `solo-json` | 65 | 384 | 253 ms | **133.1 tok/s** | 3.13 s wall, 258 W |
| `prefill-2k` | 2,454 | 64 | 1,506 ms *(warm 58 ms)* | **1,629.5 in tok/s** | 59.5 dec tok/s, 26× warm prefix speedup |
| `prefill-16k` | 19,583 | 64 | 7,761 ms *(warm 162 ms)* | **2,259.4 in tok/s** | 43.2 dec tok/s, 48× warm prefix speedup |
| `parallel-4x` | 54 | 1,024 | 358 ms / 358 ms | **209.8 agg tok/s** | 273.6 peak, 52.4 / req, 4/4 lanes |
| `parallel-8x` | 50 | 2,048 | 732 ms / 732 ms | **315.4 agg tok/s** | 394.4 peak, 39.4 / req, 8/8 lanes |
| `parallel-16x` | 50 | 4,096 | 721 ms / 721 ms | **337.5 agg tok/s** | 437.5 peak, 21.1 / req, 16/16 lanes |
| `parallel-32x` | 50 | 8,192 | 857 ms / 912 ms | **439.3 agg tok/s** | **611.1 peak**, 13.7 / req, 32/32 lanes |
| `agents-32x` | 360 | 8,179 | 1,465 ms / 1,304 ms | **175.2 agg tok/s** | 244.6 peak, 5.5 / req, 32/32 lanes |

### Test Conditions & Reproduction

- **Hardware & OS:** 1× NVIDIA GeForce RTX 5090 (`32,607 MiB`, `31,040 MiB` peak VRAM used), AMD EPYC 9B14 96-Core Processor, `773,509 MiB` host RAM, Ubuntu 24.04.1 LTS, NVIDIA driver `615.71.09`.
- **Settings:** `vok serve /path/to/NemoChonk-Nano-95B-A7B-Vok --slots 32 --context 32768 --kv 8`, `VokBench suite-v1` (`--suite full --no-thinking`), `temperature=0` on solo/prefill/parallel and standard agent sampling on `agents-32x`.

```sh
vokbench run --url http://127.0.0.1:8000 --suite full --no-thinking
```

## Precision, Quality & Limitations

- **Quantization mechanics:** Preserves the upstream FP8 (`E4M3`, block-32 `UE8M0` scales) precision on dense FFN, attention, GDP recurrent, shared expert, and output head projections, while packing all 512 routed MoE experts per layer in native MXFP4 (`PackMxfp4RoutedExperts: true`). GDP recurrent states stay in full FP32; SDSA KV caches run in FP8 (`--kv 8`, with FP16 indexer keys).
- **Quality status:** Passed exact arithmetic (`17 * 23 + 91 = 482`), strict JSON schema (`count = 42`), and long-context needle-in-a-haystack (`ALPHA-QUARTZ-88`) functional checks on the tiered RTX 5090 configuration. No formal perplexity or MMLU/SWE-bench delta against the upstream checkpoint has been published yet.
- **Limitations:**
  - **Text-only:** Vision encoder weights are omitted from this package.
  - **Host RAM & PCIe requirement on 32 GB GPUs:** Single-GPU 32 GB tiered serving pins `45.7 GiB` of host RAM for 1-way H2D cold-expert streaming (64 GB+ system RAM and PCIe Gen4/Gen5 recommended). Systems with less than 64 GB host RAM should use a 64 GB+/96 GB GPU or multi-GPU sharding (`--device gpu:0,1`).
  - **Cold startup:** Loading 55.6 GB into VRAM + pinned RAM and warming GPU kernels takes ~50 s on RTX 5090.

## Supported Hardware & OS

Legend: **✓ Verified** (tested end-to-end on physical hardware) · **△ Preview / Partial** · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **✓** | Primary verified platform (1× RTX 5090 + pinned host RAM). |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install`; untested on this 55.6 GB checkpoint. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI & CPU inference run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Native Metal preview; requires 64 GB+ unified memory, untested on this checkpoint. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only. |
| **Windows x64** | **△** | Native preview (`install.ps1`); CUDA/HIP loaders shipped, untested on this checkpoint. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **✓** NVIDIA Blackwell (`sm_120` RTX 5090 tiered). **△** Blackwell B200/RTX PRO 6000/GB10, Ada (`sm_89`), Hopper/Ampere (`sm_90`/`80`/`86`), multi-GPU `--device gpu:0,1`, AMD ROCm/HIP, Apple Metal, CPU fallback. **—** Intel Arc, Vulkan, SYCL, WebGPU. Report `△` issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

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
