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

<!-- vokbench -->
**Run it:** `vok serve vok-sh/Qwen3.8-Flash-Next-Vok` · **[Will it run on my GPU? Very likely.](#supported-hardware--os)**

**[Speed on your GPU: VokBench](https://bench.vok.sh/models/qwen3.8-flash-next)**: RTX PRO 6000 Blackwell Server Edition [237.4](https://bench.vok.sh/runs/run-01a26fae0624c2e98e29) tokens per second for one chat (2026-12-13)

<!-- /vokbench -->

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
| **1× 96 GB RTX PRO 6000** | `vok serve vok-sh/Qwen3.8-Flash-Next-Vok --slots 32 --context 65536 --kv 8 --no-vision --draft mtp` | Whole model in GPU memory, MTP; `1.30M` Q8 KV positions |
| **1× 32 GB RTX 5090 + 128 GB RAM** | `vok serve vok-sh/Qwen3.8-Flash-Next-Vok --slots 16 --context 32768 --kv 4 --no-vision --drafts 0` | Automatic GPU + pinned host-RAM expert tiering |
| **1× 32 GB RTX 5090 (64K context)** | `vok serve vok-sh/Qwen3.8-Flash-Next-Vok --slots 16 --context 65536 --kv 4 --no-vision --drafts 0` | Extended context budget |

Pre-download without serving via `vok pull vok-sh/Qwen3.8-Flash-Next-Vok`. Interactive CLI chat: `vok chat vok-sh/Qwen3.8-Flash-Next-Vok`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Qwen3.8-Flash-Next-Vok","messages":[{"role":"user","content":"Hello"}],"max_tokens":256}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`; configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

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
| RTX PRO 6000 Blackwell Server Edition | [237.4](https://bench.vok.sh/runs/run-01a26fae0624c2e98e29) | [255.2](https://bench.vok.sh/runs/run-01a26fae0624e144a3fe) | 2026-12-13 |
| RTX 5090 | [94.6](https://bench.vok.sh/runs/run-01a273738a884056519b) | [77.2](https://bench.vok.sh/runs/run-01a273738a8958af1bf2) | Vok 0.3.0, 2026-12-14 |

Tokens per second for one request: the newest [VokBench](https://bench.vok.sh/models/qwen3.8-flash-next) run of each GPU on 2026-12-31. Each number opens its run, with the command, the version and the machine.

Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

[![Vok speed on each GPU, from verified VokBench runs](https://vok.sh/vokbench/qwen3.8-flash-next.svg)](https://bench.vok.sh/models/qwen3.8-flash-next)

The RTX PRO 6000 (96 GB) holds the whole model in its memory. The RTX 5090 (32 GB) keeps a part of the experts in RAM.

## Precision, Quality & Limitations

- **Quantization mechanics:** Preserves NVIDIA ModelOpt FP4 (`E2M1` + `E4M3` block scales) linear/expert weights packed into Vok's layout, paired with a Q4_0 hashed n-gram table (`28.8 GB`). Native FP4 Tensor Cores run on Blackwell (`sm_120`/`sm_121`); other GPUs unpack in-kernel.
- **Quality status:** All VokBench runs passed the arithmetic, strict JSON schema, and 15K-token needle retrieval gates (`exact_pass=1`). A formal perplexity or MMLU delta versus upstream `nvidia/Qwen3.8-Flash-Next-NVFP4` / BF16 has not been published yet; pass `--exact` for FP32 accumulation.
- **Tiered-mode limitation:** On 32 GB GPUs, expert weights stream across PCIe from pinned host RAM; disable MTP (`--drafts 0`) so draft verification does not multiply PCIe expert transfers.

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
