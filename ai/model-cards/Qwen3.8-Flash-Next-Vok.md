---
language:
- en
- zh
- ko
- ja
- multilingual
license: other
license_name: nvidia-open-model-license
license_link: LICENSE
base_model:
- nvidia/Qwen3.8-Flash-Next-NVFP4
- Qwen/Qwen3.8-Flash-Next
base_model_relation: quantized
pipeline_tag: image-text-to-text
tags:
- vok
- qwen3.8
- qwen4
- moe
- quantized
- fp4
- safetensors
- mtp
- speculative-decoding
- vision-language
- openai-compatible
- anthropic-compatible
- mcp
---

# Qwen3.8-Flash-Next-Vok

Pre-converted multimodal Vok package of [`Qwen/Qwen3.8-Flash-Next`](https://huggingface.co/Qwen/Qwen3.8-Flash-Next) (125B total / 6B active MoE across 512 experts per layer + 51B hashed n-gram table + 4B native MTP drafter + vision tower), converted from [`nvidia/Qwen3.8-Flash-Next-NVFP4`](https://huggingface.co/nvidia/Qwen3.8-Flash-Next-NVFP4). Runs 100% VRAM-resident on one 96 GB RTX PRO 6000 with MTP, or tiered on a single 32 GB RTX 5090 + 128 GB RAM.

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/Qwen3.8-Flash-Next-Vok/tree/fp4) (`main`, identical weights). Run with `vok serve vok-sh/Qwen3.8-Flash-Next-Vok`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: gizstack` in published `config.json`; fresh `vok convert` writes `vok`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **103.3 GB** (`96.2 GiB`) — `72.09 GB` model + `28.80 GB` Q4_0 n-grams + `1.51 GB` MTP + `898 MB` vision |
| **VRAM / System RAM** | **96 GB VRAM** (100% resident + MTP) **or** **32 GB VRAM + 128 GB RAM** (96 GB RAM minimum, automatic tiered) |
| **Quantization** | Vok FP4 (`E2M1` + `E4M3` block scales) routed experts & linears, Q4_0 hashed n-grams |
| **Speculative drafter** | Native 1-layer MoE + hyper-connection MTP (`--draft mtp` on resident 96 GB; `--drafts 0` on 32 GB tiered) |
| **Modality** | Vision + text (`visual.safetensors` loaded on demand; pass `--no-vision` for text-only) |
| **Minimum runtime** | **`vok >= 0.4.6`** (Apache-2.0) |
| **License** | Weights: **NVIDIA Open Model License** + **Qwen Community License 1.0** ([`LICENSE`](LICENSE)) · Runtime: **Apache-2.0** |

## Quick Start

### 1. Install `vok`

```sh
# Linux (x86-64, ARM64) & macOS (Apple Silicon, Intel)
curl -fsSL https://vok.sh/install | sh -s -- --profile ai
```

```powershell
# Windows x64 (PowerShell)
$env:VOK_INSTALL_PROFILE='ai'; irm https://vok.sh/install.ps1 | iex
```

Offline SHA-256-verified release archives are published at [vok.sh/packages](https://vok.sh/packages) (with `SHA256SUMS` mirrored at [GitHub Releases](https://github.com/vok-sh/vok/releases/latest)).

### 2. Start Serving

| Hardware | Command | Notes |
| --- | --- | --- |
| **1× 96 GB RTX PRO 6000** *(verified, VRAM-resident + MTP)* | `vok serve vok-sh/Qwen3.8-Flash-Next-Vok --slots 32 --context 65536 --kv 8 --no-vision --draft mtp` | `1.30M` Q8 KV pool; `255 tok/s` solo |
| **1× 32 GB RTX 5090 + 128 GB RAM** *(verified, tiered)* | `vok serve vok-sh/Qwen3.8-Flash-Next-Vok --slots 16 --context 32768 --kv 4 --no-vision --drafts 0` | Automatic GPU + pinned host-RAM expert tiering |
| **1× 32 GB RTX 5090 (64K context)** | `vok serve vok-sh/Qwen3.8-Flash-Next-Vok --slots 16 --context 65536 --kv 4 --no-vision --drafts 0` | Extended context budget |

Pre-download without serving via `vok pull vok-sh/Qwen3.8-Flash-Next-Vok`. Interactive CLI chat: `vok chat vok-sh/Qwen3.8-Flash-Next-Vok`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Qwen3.8-Flash-Next-Vok","messages":[{"role":"user","content":"Hello"}],"max_tokens":256}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`; configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

## Benchmarks

[![Vok speed on each GPU, from verified VokBench runs](https://vok.sh/vokbench/qwen3.8-flash-next.svg)](https://bench.vok.sh/models/qwen3.8-flash-next)

Live run records live on [VokBench](https://bench.vok.sh/models/qwen3.8-flash-next). All runs below passed all 3 VokBench dynamic correctness gates (`exact_pass=1`: arithmetic, strict JSON schema, 15K-token needle retrieval).

### 1× RTX PRO 6000 Blackwell Server Edition (96 GB GDDR7, VRAM-Resident + MTP)

Ubuntu 24.04, CUDA (`sm_120`, driver `610.57.04`), Intel Xeon 6530P, `--slots 32 --context 65536 --kv 8 --no-vision --draft mtp` (`1.30M` Q8 KV pool, `28.8 GB` Q4_0 n-gram table mapped for GPU access):

| Workload | Concurrency | Solo tok/s | Aggregate tok/s | Peak tok/s | Prefill tok/s | TTFT (p50) | Power |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `1× Code` | 1 | **255.2** | **255.2** | 255.2 | — | 74 ms | 296 W |
| `1× JSON` | 1 | **247.6** | **247.6** | 247.6 | — | 70 ms | 284 W |
| `1× Prose` | 1 | **237.4** | **237.4** | 237.4 | — | 138 ms | 299 W |
| `1× Chat` | 1 | **229.6** | **229.6** | 229.6 | — | 64 ms | 304 W |
| `Prefill 2K` | 1 | 163.6 | 163.6 | 163.6 | **6,753** | 408 ms (86 ms warm) | 255 W |
| `Prefill 16K` | 1 | 141.6 | 141.6 | 141.6 | **8,317** | 2,692 ms (137 ms warm) | 297 W |
| `4× Parallel` | 4 | 102.5 | **409.9** | 462 | — | 99 ms | 365 W |
| `8× Parallel` | 8 | 74.7 | **597.8** | 818 | — | 93 ms | 329 W |
| `16× Parallel` | 16 | 32.6 | **522.1** | 1,238 | — | 123 ms | 327 W |
| `32× Parallel` *(warm swarm)* | 32 | 39.2 | **1,253** | 2,608 | — | 208 ms | 374 W |
| `32× Agents` | 32 | 11.1 | **356.0** | 1,852 | — | 434 ms | 298 W |

### 1× RTX 5090 (32 GB GDDR7 + 108 GB RAM, Automatic Tiered VRAM + Host RAM)

Ubuntu 24.04, CUDA (`sm_120`, driver `610.57.04`), AMD EPYC 9655, `--slots 16 --context 32768 --kv 4 --no-vision --drafts 0`:

| Workload | Concurrency | Solo tok/s | Aggregate tok/s | Peak tok/s | TTFT (p50) | Power |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `1× Prose` | 1 | **66.9** | **66.9** | 66.9 | 390 ms | 174 W |
| `1× Code` | 1 | **54.4** | **54.4** | 54.4 | 385 ms | 146 W |
| `1× JSON` | 1 | **52.8** | **52.8** | 52.8 | 406 ms | 176 W |
| `1× Chat` | 1 | **44.1** | **44.1** | 44.1 | 531 ms | 163 W |
| `4× Parallel` | 4 | 22.8 | **91.1** | 112 | 658 ms | 170 W |
| `16× Parallel` | 16 | 5.2 | **83.5** | 115 | 747 ms | 153 W |
| `16× Agents` | 16 | 4.5 | **71.9** | 115 | 2,995 ms | 146 W |

Tiered cold prefill on 1× RTX 5090: **804 tok/s** on 2.7K prompts (`3,425 ms` cold → `112 ms` warm) and **792 tok/s** on 22.4K prompts (`28,256 ms` cold → `120 ms` warm).

### Reproduce

```sh
vokbench run --url http://127.0.0.1:8000 --suite full --concs 4,8,16,32 --no-thinking
```

## Precision, Quality & Limitations

- **Quantization mechanics:** Preserves NVIDIA ModelOpt FP4 (`E2M1` + `E4M3` block scales) linear/expert weights packed into Vok's layout, paired with a Q4_0 hashed n-gram table (`28.8 GB`). Native FP4 Tensor Cores run on Blackwell (`sm_120`/`sm_121`); other GPUs unpack in-kernel.
- **Quality status:** All VokBench runs passed the arithmetic, strict JSON schema, and 15K-token needle retrieval gates (`exact_pass=1`). A formal perplexity or MMLU delta versus upstream `nvidia/Qwen3.8-Flash-Next-NVFP4` / BF16 has not been published yet; pass `--exact` for FP32 accumulation.
- **Tiered-mode limitation:** On 32 GB GPUs, expert weights stream across PCIe from pinned host RAM; disable MTP (`--drafts 0`) so draft verification does not multiply PCIe expert transfers.

## Supported Hardware & OS

Legend: **✓ Verified** (benchmarked end-to-end with VokBench `exact_pass=1`) · **△ Preview / Partial** · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **✓** | Verified on RTX PRO 6000 (96 GB) and RTX 5090 (32 GB). |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install` (`sm_121` support); untested on this 103 GB checkpoint. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI & CPU inference run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Native Metal preview; requires 128 GB+ unified memory, untested on this checkpoint. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only. |
| **Windows x64** | **△** | Native preview (`install.ps1`); untested on this 103 GB checkpoint. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **✓** NVIDIA Blackwell (`sm_120`: RTX PRO 6000 96 GB resident, RTX 5090 32 GB tiered). **△** B200, Ada/Hopper/Ampere, AMD ROCm/HIP (128 GB+ UMA Strix Halo / MI300X), Apple Metal, CPU fallback. **—** Intel Arc, Vulkan, SYCL, WebGPU. Report `△` issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

## Files, Provenance & Verification

Full per-file SHA-256 digests live in [`SHA256SUMS.txt`](SHA256SUMS.txt) (`sha256sum -c SHA256SUMS.txt`).

| File | Size | Role / Precision | Source |
| --- | ---: | --- | --- |
| `model.safetensors` | 72.09 GB | FP4 routed experts + quantized linear weights | Converted via `vok convert --weights fp4 --head fp4 --ngrams 4` from [`nvidia/Qwen3.8-Flash-Next-NVFP4`](https://huggingface.co/nvidia/Qwen3.8-Flash-Next-NVFP4) |
| `ngrams.safetensors` | 28.80 GB | Q4_0 hashed n-gram embedding table | Same upstream source |
| `mtp/model.safetensors` | 1.51 GB | Native 1-layer MoE + hyper-connection MTP drafter | Same upstream source |
| `visual.safetensors` | 898 MB | Multimodal vision tower (loaded on demand) | Same upstream source |
| Tokenizer, chat template, configs | < 20 MB | Upstream tokenizer, Jinja template, [`LICENSE`](LICENSE), [`SHA256SUMS.txt`](SHA256SUMS.txt) | Same upstream source |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc. with no fine-tuning; does not imply endorsement by NVIDIA or Alibaba Cloud. Weights are governed by the [NVIDIA Open Model License](https://www.nvidia.com/en-us/agreements/enterprise-software/nvidia-open-model-license/) and [Qwen Community License 1.0](https://huggingface.co/Qwen/Qwen3.8-Flash-Next/blob/main/LICENSE) ([`LICENSE`](LICENSE)). Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Qwen3.8-Flash-Next-Vok/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{vok2026qwen38flashnextnv4,
  title        = {Qwen3.8-Flash-Next-Vok: FP4 Vok, MTP, and Q4 N-Gram Weights for Single-GPU Serving},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Qwen3.8-Flash-Next-Vok}},
  note         = {Converted from nvidia/Qwen3.8-Flash-Next-NVFP4 (based on Qwen/Qwen3.8-Flash-Next); benchmarks at https://bench.vok.sh/models/qwen3.8-flash-next}
}
```
