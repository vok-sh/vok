---
language:
- en
- zh
- ko
- ja
- multilingual
license: apache-2.0
license_link: LICENSE
base_model:
- thinkingmachines/Inkling-2-Mini
- incoai/Inkling-2-Mini-DFlash2
base_model_relation: quantized
pipeline_tag: image-text-to-text
tags:
- vok
- inkling2
- moe
- looped-transformer
- quantized
- cb4
- codebook
- safetensors
- dflash2
- speculative-decoding
- vision-language
- openai-compatible
- anthropic-compatible
- mcp
---

# Inkling-2-Mini-Vok-Q4

Pre-converted multimodal Vok 4-bit codebook package of [`thinkingmachines/Inkling-2-Mini`](https://huggingface.co/thinkingmachines/Inkling-2-Mini) (26.4B total / 3.4B active looped MoE, 48 layer visits, 23-layer ViT vision encoder) bundled with [`incoai/Inkling-2-Mini-DFlash2`](https://huggingface.co/incoai/Inkling-2-Mini-DFlash2). Shrinks the `~20.2 GB` mixed NVFP4/MXFP8/BF16 upstream checkpoint by 23% to `15.54 GB` with zero local conversion.

> **Format & Compatibility:** Branches [`cb4`](https://huggingface.co/vok-sh/Inkling-2-Mini-Vok-Q4/tree/cb4) (`main`, identical weights). Run with `vok serve vok-sh/Inkling-2-Mini-Vok-Q4`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: gizstack` in published `config.json`; fresh `vok convert` writes `vok`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **15.54 GB** (`14.48 GiB`) — `14.48 GB` model + `636.6 MB` ViT + `420.6 MB` DFlash-2 + `11.01 MB` tokenizer/configs |
| **VRAM / System RAM** | **24 GB VRAM recommended** (verified RTX 4090 & 32+ GiB UMA Strix Halo); headless 16 GB possible with `--kv 4 --reserve 0` |
| **Quantization** | Vok 4-bit codebook (`cb4`, group size 128) |
| **Speculative drafter** | Bundled DFlash-2 block drafter (`--draft block`, default; use `--drafts 0` at concurrency ≥ 8) |
| **Modality** | Vision + text (`visual.safetensors` loaded on demand; pass `--no-vision` for text-only) |
| **Minimum runtime** | **`vok >= 0.4.6`** (Apache-2.0) |
| **License** | Weights, drafter, toolchain, and `@vok/llm`: **Apache-2.0** ([`LICENSE`](LICENSE)) |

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
| **24 GB+ NVIDIA (RTX 4090 / 5090)** *(verified on 4090)* | `vok serve vok-sh/Inkling-2-Mini-Vok-Q4 --port 8000 --slots 8 --context 65536` | Bundled DFlash-2 auto-enabled (`174–237 tok/s`) |
| **AMD ROCm / HIP (Strix Halo 32+ GiB UMA)** *(verified)* | `vok serve vok-sh/Inkling-2-Mini-Vok-Q4 --port 8000 --slots 4 --context 32768 --kv 4` | `47.7 tok/s` (+60% vs raw upstream NVFP4) |
| **16 GB NVIDIA (headless / preview)** | `vok serve vok-sh/Inkling-2-Mini-Vok-Q4 --port 8000 --slots 2 --context 16384 --kv 4 --reserve 0` | Tight fit; `--reserve 0` can OOM if a desktop compositor shares the GPU |

Pre-download without serving via `vok pull vok-sh/Inkling-2-Mini-Vok-Q4`. Interactive CLI chat: `vok chat vok-sh/Inkling-2-Mini-Vok-Q4`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Inkling-2-Mini-Vok-Q4","messages":[{"role":"user","content":"Solve: if 3x + 7 = 28, what is x^2 + 1?"}],"reasoning_effort":"medium","max_tokens":512,"temperature":0}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`; configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

## Benchmarks

Direct empirical measurements on Vok (`temperature=0`, `reasoning_effort=medium`, 8-prompt suite on RTX 4090 and 4-prompt math/code/prose/Korean suite on Radeon 8060S).

### 1× NVIDIA RTX 4090 (24 GB, `sm_89`)

| Measurement | Result | Notes |
| --- | ---: | --- |
| 1-row decode step (no-draft graph replay) | **6.63 ms** (`150 tok/s`) | Pure autoregressive (`--drafts 0`) |
| Single-stream decode with DFlash-2 (8-prompt median) | **174 tok/s** | Code & math prompts reach **200–237 tok/s** |
| DFlash-2 accepted tokens / 8-token block | Math **4.54** · Python **6.11** · English prose **2.50** · Korean **1.96** | Greedy, `effort=medium` |
| Prefill throughput (needle @50% depth) | `4K` **1,235** · `8K` **2,250** · `16K` **3,088** · `32K` **2,843** · `64K` **2,342 tok/s** | Exact needle recall verified at 8K, 16K, 32K |
| 8 concurrent streams (`--slots 8`, no-draft / DFlash-2) | **62 tok/s/req** (348–496 agg) / **53 tok/s/req** | Use `--drafts 0` for heavy multi-user batches |

### AMD Radeon 8060S (Strix Halo `gfx1151`, ROCm 7.2.1)

| Measurement | Raw Upstream NVFP4 | Vok CB4 (no-draft) | Vok CB4 + DFlash-2 |
| --- | ---: | ---: | ---: |
| Single-stream decode (4-prompt avg) | 29.8 tok/s | 37.6–40.7 tok/s | **47.7 tok/s** (+60% vs raw NVFP4) |
| Prefill (`1,024` tokens) | — | **862–882 tok/s** | **862–882 tok/s** |
| Multi-turn cached TTFT (`249/262` cached) | — | — | **196 ms** |

### Reproduce

The tables above reflect internal suite runs prior to VokBench; benchmark standard workloads on your own hardware with:

```sh
vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --suite full --concs 1,4
```

## Precision, Quality & Limitations

### Internal Spot Checks (`temperature=0`, `reasoning_effort=medium`)

| Internal Check | Upstream NVFP4 (Raw) | Vok CB4 (`model.safetensors`) |
| --- | ---: | ---: |
| Multi-domain text exam (67 tasks: reasoning, code, tools, format, multilingual, knowledge) | 62 / 67 | **62 / 67** |
| AIME math subset (6 problems) | 6 / 6 | **6 / 6** |
| Multimodal vision exam (17 tasks: photos, OCR, receipts, charts) | — | **16 / 17** (`~3 s/image`) |

These are internal regression spot checks rather than a full public perplexity or benchmark suite; pass `--exact` whenever FP32 accumulation is needed.

### Limitations

- **MoE speculative batching trade-off:** Each token activates 8 of 128 experts, so drafting 8 tokens simultaneously activates `~39–52` unique experts on batch 1 (+16% to +71% speedup depending on domain), whereas at concurrency `>= 8` the extra expert reads make `--drafts 0` faster than DFlash-2.
- **Recommended reasoning effort:** Use `reasoning_effort=medium` for agent/tool workloads (the upstream template defaults to `high`, which tends to over-think before tool calls).
- **16 GB VRAM warning:** The 16 GB `--reserve 0` preset leaves almost no free VRAM for a desktop compositor; use a headless GPU or 24 GB+ VRAM for reliable multi-turn sessions.

## Supported Hardware & OS

Legend: **✓ Verified** (benchmarked end-to-end on physical hardware) · **△ Preview / Partial** · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **✓** | Primary verified platform (RTX 4090 CUDA, Strix Halo ROCm). |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install` (`sm_121` support); untested on this checkpoint. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI & CPU inference run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Native Metal preview; not yet benchmarked on Inkling-2-Mini. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only. |
| **Windows x64** | **△** | Native preview (`install.ps1`); CUDA/HIP loaders shipped, untested on this checkpoint. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **✓** NVIDIA Ada (RTX 4090 `sm_89`), AMD RDNA 3.5 (Strix Halo `gfx1151`). **△** Blackwell (`sm_100`–`sm_121`), Ada 16 GB cards, Hopper/Ampere/Turing, discrete RDNA 3/4/2/CDNA, Apple Metal, multi-GPU, CPU fallback. **—** Intel Arc, Vulkan, SYCL, WebGPU. Report `△` issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

## Files, Provenance & Verification

Total footprint: **15.54 GB** (`15,544,497,034` bytes; full digests in [`SHA256SUMS.txt`](SHA256SUMS.txt), verify with `sha256sum -c SHA256SUMS.txt`).

| File | Size | Format / Role | SHA-256 (prefix) |
| --- | ---: | --- | --- |
| `model.safetensors` | 14.48 GB | 4-bit codebook (`cb4`, group 128, Vok) from [`thinkingmachines/Inkling-2-Mini`](https://huggingface.co/thinkingmachines/Inkling-2-Mini) | `ea8d65ab8353d509` |
| `visual.safetensors` | 636.6 MB | Native 23-layer ViT vision encoder | `adbace3af44c5a29` |
| `drafter/model.safetensors` | 420.6 MB | Bundled DFlash-2 block drafter from [`incoai/Inkling-2-Mini-DFlash2`](https://huggingface.co/incoai/Inkling-2-Mini-DFlash2) | `3fd4b15b26133ba7` |
| `tokenizer.json` + configs | 11.01 MB | Upstream tokenizer, Jinja chat template, generation config | see `SHA256SUMS.txt` |
| `LICENSE` | 11.4 KB | Apache-2.0 license | `cfc7749b96f63bd3` |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by Thinking Machines Lab or IncoAI. Weights, drafter, and Vok runtime are Apache-2.0 ([`LICENSE`](LICENSE)). Changelog: [vok.sh/changelog](https://vok.sh/changelog) · Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Inkling-2-Mini-Vok-Q4/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{inkling-2-mini-vok-q4,
  title        = {Inkling-2-Mini-Vok-Q4: 4-Bit Codebook Weights and Bundled DFlash-2 Drafter},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Inkling-2-Mini-Vok-Q4}},
  note         = {Quantized from thinkingmachines/Inkling-2-Mini with incoai/Inkling-2-Mini-DFlash2 (Apache-2.0)}
}
```
