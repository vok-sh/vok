---
language:
- en
- zh
- ko
- ja
- multilingual
license: apache-2.0
license_link: LICENSE
base_model: Qwen/Qwen3.5-9B
base_model_relation: quantized
pipeline_tag: image-text-to-text
tags:
- vok
- qwen3_5
- deltanet
- quantized
- cb4
- codebook
- hadamard
- safetensors
- mtp
- speculative-decoding
- vision-language
- openai-compatible
- anthropic-compatible
- mcp
---

# Qwen3.5-9B-Vok-Q4

Pre-converted multimodal Vok 4-bit codebook package of [`Qwen/Qwen3.5-9B`](https://huggingface.co/Qwen/Qwen3.5-9B) (24 Gated DeltaNet layers, 8 full-attention layers, native Multi-Token Prediction speculative head, and vision tower). Shrinks the `~19 GB` upstream BF16 checkpoint by 2.6× to `7.43 GB` so weights plus `120K+` 4-bit KV cache positions fit inside an 8 GB consumer GPU.

> **Format & Compatibility:** Branches [`cb4`](https://huggingface.co/vok-sh/Qwen3.5-9B-Vok-Q4/tree/cb4) (`main`, identical weights). Run with `vok serve vok-sh/Qwen3.5-9B-Vok-Q4`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: gizstack` in published `config.json`; fresh `vok convert` writes `vok`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **7.43 GB** (`6.92 GiB`) — `6.51 GB` model + `912.1 MB` on-demand vision tower + `9.11 MB` tokenizer/configs |
| **VRAM / System RAM** | **8 GB VRAM minimum** (`~4.4 GB` resident linears + `~118K–122.5K` 4-bit KV positions); 12–24 GB+ for 8-bit KV |
| **Quantization** | Hadamard 4-bit codebook (`cb4`) linears, 6-bit LM head, native MTP head |
| **Speculative drafter** | Built-in native MTP head (enabled by default; disable with `--drafts 0`) |
| **Modality** | Vision + text (`visual.safetensors` loaded on demand; pass `--no-vision` for text-only) |
| **Minimum runtime** | **`vok >= 0.4.6`** (Apache-2.0) |
| **License** | Weights, toolchain, and `@vok/llm`: **Apache-2.0** ([`LICENSE`](LICENSE)) |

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
| **8 GB NVIDIA (RTX 4060 / 3060 Ti / 4070M)** | `vok serve vok-sh/Qwen3.5-9B-Vok-Q4 --port 8000 --slots 4 --context 65536 --kv 4 --rows 512` | Leaves `~1.4 GB` VRAM free for desktop compositor |
| **12–24 GB+ NVIDIA** | `vok serve vok-sh/Qwen3.5-9B-Vok-Q4 --port 8000 --slots 16 --context 131072 --kv 8` | Higher concurrency & 8-bit KV |
| **AMD ROCm / HIP & Apple Silicon (Metal)** | `vok serve vok-sh/Qwen3.5-9B-Vok-Q4 --port 8000 --slots 4 --context 32768 --kv 4` | Unified-memory / ROCm preset |

Pre-download without serving via `vok pull vok-sh/Qwen3.5-9B-Vok-Q4`. Interactive CLI chat: `vok chat vok-sh/Qwen3.5-9B-Vok-Q4`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Qwen3.5-9B-Vok-Q4","messages":[{"role":"user","content":"Explain Gated DeltaNet vs standard softmax attention in 3 bullets."}],"max_tokens":256,"temperature":0}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`; configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

## Benchmarks

**Status:** Dedicated end-to-end throughput runs for `Qwen3.5-9B-Vok-Q4` itself have not been published yet.

For hardware sizing only, `Qwen3.5-9B-Vok-Q4` has identical `Qwen3_5ForConditionalGeneration` tensor shapes (`6,510,158,272` B `model.safetensors`, `912,053,704` B `visual.safetensors`, 24 DeltaNet + 8 Attention + 1 MTP layer) to [`vok-sh/Ornith-1.5-9B-Vok-Q4`](https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4). Shape-determined figures measured on that identical architecture (prefill, non-speculative `--drafts 0` step speed, and VRAM/KV capacity):

| Hardware *(shape-matched reference, NOT directly measured on Qwen3.5-9B)* | Setup | No-Draft Decode (`--drafts 0`) | 1K Prefill | KV Capacity in VRAM |
| --- | --- | ---: | ---: | ---: |
| **8 GB NVIDIA RTX 4060 Laptop (`sm_89`)** | `--slots 4 --context 65536 --kv 4` | `51 tok/s` | `1,532 tok/s` | `118K–122.5K` positions (`1.47 GB` VRAM free) |
| **AMD Radeon 8060S (Strix Halo `gfx1151`)** | `--slots 4 --context 32768 --kv 4` | `~48 tok/s` | `886–895 tok/s` | Full UMA context |

Effective speculative decode speed with native MTP depends on Qwen3.5-9B's own token acceptance rate and cannot be extrapolated from another fine-tune without running it. Benchmark your own hardware directly with:

```sh
vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --suite full --concs 1,2,4
```

## Precision, Quality & Limitations

- **Quantization format:** Hadamard 4-bit codebook (`cb4`) linear weights + 6-bit LM head reduce memory by `~2.6×` versus BF16. No formal KL divergence, perplexity, or MMLU delta against upstream BF16 `Qwen/Qwen3.5-9B` has been published yet; pass `--exact` for FP32 accumulation.
- **8 GB VRAM headroom:** When sharing an 8 GB GPU with a desktop display compositor, keep `--kv 4 --rows 512` to preserve `~1.4 GB` free VRAM for the OS.
- **Drafting:** Logit-shaping options (`response_format`, penalties, `logit_bias`, `logprobs`) run without speculative drafts.

## Supported Hardware & OS

Legend: **✓ Verified** (directly benchmarked on this checkpoint) · **△ Preview / Partial** (code path shipped; identical 9B architecture verified on Linux CUDA/ROCm, direct `Qwen3.5-9B-Vok-Q4` runs pending) · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **△** | Primary platform; identical 9B DeltaNet architecture verified on RTX 4060M & Strix Halo, dedicated `Qwen3.5-9B` runs pending. |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install` (`sm_121` support); active preview. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI & CPU inference run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Native Metal preview; 9B throughput not yet benchmarked. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only. |
| **Windows x64** | **△** | Native preview (`install.ps1`); CUDA/HIP loaders shipped. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **△** NVIDIA Blackwell/Ada/Hopper/Ampere/Turing, AMD ROCm/HIP (`gfx11xx`/`gfx12xx`/`gfx90a`+), Apple Metal, multi-GPU, CPU fallback (same 9B DeltaNet kernel path verified on RTX 4060M `sm_89` and Strix Halo `gfx1151`). **—** Intel Arc, Vulkan, SYCL, WebGPU. Report issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

## Files, Provenance & Verification

Total footprint: **7.43 GB** (`7,431,341,384` bytes; full digests in [`SHA256SUMS.txt`](SHA256SUMS.txt), verify with `sha256sum -c SHA256SUMS.txt`).

| File | Size | Format / Role | SHA-256 (prefix) |
| --- | ---: | --- | --- |
| `model.safetensors` | 6.51 GB | Hadamard 4-bit codebook (`cb4`) + 6-bit head + MTP from [`Qwen/Qwen3.5-9B`](https://huggingface.co/Qwen/Qwen3.5-9B) | `c75b6f7a8d0f4206` |
| `visual.safetensors` | 912.1 MB | Native Qwen3.5 vision encoder (loaded on demand) | `292376abb7e1f6cb` |
| `tokenizer.json` + configs | 9.11 MB | Upstream tokenizer, Jinja chat template, generation config | see `SHA256SUMS.txt` |
| `LICENSE` | 11.5 KB | Upstream Apache-2.0 license from `Qwen/Qwen3.5-9B` | `bbedc3fda3305820` |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by Alibaba Cloud or Qwen. Weights and runtime are Apache-2.0 ([`LICENSE`](LICENSE)). Changelog: [vok.sh/changelog](https://vok.sh/changelog) · Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Qwen3.5-9B-Vok-Q4/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{qwen3.5-9b-vok-q4,
  title        = {Qwen3.5-9B-Vok-Q4: Hadamard 4-Bit Codebook Weights for 8 GB Consumer GPUs},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Qwen3.5-9B-Vok-Q4}},
  note         = {Quantized from Qwen/Qwen3.5-9B (Apache-2.0)}
}
```
