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
- Qwen/Qwen3.8-27B
- nvidia/Qwen3.8-27B-NVFP4
- incoai/Qwen3.8-27B-DFlash2
base_model_relation: quantized
pipeline_tag: image-text-to-text
tags:
- vok
- qwen3_8
- qwen3_5
- deltanet
- quantized
- fp4
- fp4-attention
- safetensors
- dflash2
- speculative-decoding
- vision-language
- openai-compatible
- anthropic-compatible
- mcp
---

# Qwen3.8-27B-Vok-NV4

Pre-converted multimodal Vok package of [`Qwen/Qwen3.8-27B`](https://huggingface.co/Qwen/Qwen3.8-27B) (dense 27B hybrid DeltaNet + native vision tower), preserving NVIDIA ModelOpt-calibrated NVFP4 weights from [`nvidia/Qwen3.8-27B-NVFP4`](https://huggingface.co/nvidia/Qwen3.8-27B-NVFP4) and bundling the 5-layer [`incoai/Qwen3.8-27B-DFlash2`](https://huggingface.co/incoai/Qwen3.8-27B-DFlash2) block drafter. Runs end-to-end W4A4 + NVFP4 KV attention (`742K` shared KV positions) on one 32 GB RTX 5090.

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/Qwen3.8-27B-Vok-NV4/tree/fp4) (`main`, identical weights). Run with `vok serve vok-sh/Qwen3.8-27B-Vok-NV4`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: gizstack` in published `config.json`; fresh `vok convert` writes `vok`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **19.55 GB** (`18.21 GiB`) — `17.41 GB` model + `1.21 GB` DFlash-2 drafter + `921.5 MB` vision + `9.16 MB` tokenizer/configs |
| **VRAM / System RAM** | **24 GB VRAM minimum** (4-bit KV); **32 GB RTX 5090 verified** (`742,176` NVFP4 KV positions across 8 slots) |
| **Quantization** | ModelOpt-calibrated NVFP4 (`E2M1` + `E4M3` micro-scales) linears/head, Q4 DFlash-2 drafter; supports `--kv nv4|4|8|16` |
| **Speculative drafter** | Bundled 5-layer DFlash-2 block drafter (`--draft block`, default; disable with `--drafts 0`) |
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
| **32 GB Blackwell (RTX 5090)** *(verified)* | `vok serve vok-sh/Qwen3.8-27B-Vok-NV4 --port 8000 --slots 8 --context 262144 --kv nv4` | Native FP4 Tensor Cores + NVFP4 KV (`742K` positions) |
| **24 GB NVIDIA (RTX 4090)** *(recommended, preview)* | `vok serve vok-sh/Qwen3.8-27B-Vok-NV4 --port 8000 --slots 4 --context 32768 --kv 4` | In-kernel FP4 unpack + 4-bit KV |
| **AMD ROCm / HIP (32+ GiB UMA)** *(recommended, preview)* | `vok serve vok-sh/Qwen3.8-27B-Vok-NV4 --port 8000 --slots 4 --context 32768 --kv 4 --drafts 3` | In-kernel unpack |
| **Multi-GPU 1M context sharding** | `vok serve vok-sh/Qwen3.8-27B-Vok-NV4 --device gpu:0,1 --slots 8 --context 1048576 --kv nv4` | Pipeline sharding (`--gpus` launches replicas) |

Pre-download without serving via `vok pull vok-sh/Qwen3.8-27B-Vok-NV4`. Interactive CLI chat: `vok chat vok-sh/Qwen3.8-27B-Vok-NV4`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Qwen3.8-27B-Vok-NV4","messages":[{"role":"user","content":"Prove that the sum of the first n odd positive integers is n^2."}],"max_tokens":512,"temperature":0}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`; configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

## Benchmarks

Measured directly on **1× NVIDIA RTX 5090 (32 GB, `sm_120`)** with `--slots 8 --context 262144 --kv nv4`, `temperature=0`, 8-prompt reasoning/coding suite (`prompts8.json`), and 50%-depth needle-in-a-haystack:

| Measurement | Result | Details |
| --- | ---: | --- |
| Prefill `1K` | **14,184 tok/s** | `1,078` tokens in `75 ms` |
| Prefill `4K` / `8K` / `16K` | **14,460** / **14,595** / **14,146 tok/s** | 2,048-row step |
| Prefill `32K` | **13,097 tok/s** | First token in `2.5 s` |
| Prefill `128K` | **9,097 tok/s** | `131K` tokens in `14.4 s` |
| Decode `c1` (reasoning & code, 3 runs) | **349 / 352 / 353 tok/s** | First token `17 ms` |
| Decode `c8` (8 concurrent chats, 3 runs) | **191 / 221 / 235 tok/s per chat** | Median per chat across 8 streams (`~1,768` tok/s sum) |
| Decode by workload regime (`c1`) | No drafts: `~60` · Random prose: `135–157` · Code/math: `~350` · Context edit: **1,279 tok/s** | Speculative verification preserves target distribution |
| Shared KV pool capacity | **742,176 positions** | 8 slots sharing one pool (`689,856` positions at 12 slots) |

### Reproduce

The table above reflects internal suite runs prior to VokBench; benchmark standard workloads on your own hardware with:

```sh
vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --suite full --concs 1,4,8
```

## Precision, Quality & Limitations

End-to-end NVFP4 keeps weights, activations (**W4A4**), and KV cache (**`--kv nv4`**) in FP4 on Blackwell (`sm_120`/`sm_121`). Measured on the same NVFP4 weights (English corpus) against `--exact` (FP32 activations + FP16 KV):

| Configuration | Length | KL Divergence | Top-1 Agreement |
| --- | ---: | ---: | ---: |
| NVFP4 W4A4 linears, 16-bit KV | `4K` | `0.0319` | `92%` |
| NVFP4 W4A4 linears + **NVFP4 KV (`--kv nv4`)** | `4K` | `0.0393` | `90%` |
| NVFP4 W4A4 linears + **NVFP4 KV (`--kv nv4`)** | `16K` | `0.0406` | `91%` |
| Needle-in-a-Haystack (`--kv nv4`) | `32K` (10/50/90%), `100K` (50%), `200K` (5 depths) | — | **100% exact recall** (`12/12` + `5/5`) |

Nearly all KL divergence comes from W4A4 activation rounding (typical of FP4 activation paths); switching KV from 16-bit to NVFP4 adds `~0.007` nats of KL while quadrupling KV capacity.

### Limitations

- **Blackwell required for peak NVFP4 speed:** Hardware FP4 Tensor Core GEMM and FP4 Flash Attention (`--kv nv4`) require NVIDIA Blackwell (`sm_120`/`sm_121`). On RTX 4090/3090/AMD/Apple GPUs, pass `--kv 4` or `--kv 8`.
- **Single-GPU context ceiling:** One 32 GB card holds `~742K` NVFP4 KV positions; a full 1M context requires multi-GPU sharding (`--device gpu:0,1`).
- **Strict precision & BF16 baseline:** Pass `--exact` for FP32 accumulation. An independent BF16-vs-NVFP4 MMLU/PPL delta has not been published yet.

## Supported Hardware & OS

Legend: **✓ Verified** (benchmarked end-to-end on physical hardware) · **△ Preview / Partial** · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **✓** | Primary verified platform (RTX 5090 CUDA). |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install` (`sm_121` support); untested on this checkpoint. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI & CPU inference run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Native Metal preview; 27B throughput not yet benchmarked. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only. |
| **Windows x64** | **△** | Native preview (`install.ps1`); CUDA/HIP loaders shipped, untested on this checkpoint. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **✓** NVIDIA Blackwell (`sm_120` RTX 5090). **△** B200/RTX PRO 6000, Ada (`sm_89`), Hopper/Ampere (`sm_90`/`80`/`86`), Turing (`sm_75`), AMD ROCm/HIP (`gfx11xx`/`gfx12xx`/`gfx90a`+), Apple Metal, multi-GPU (`--device gpu:0,1`), CPU fallback. **—** Intel Arc, Vulkan, SYCL, WebGPU. Report `△` issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

## Files, Provenance & Verification

Total footprint: **19.55 GB** (`19,553,517,231` bytes; full digests in [`SHA256SUMS.txt`](SHA256SUMS.txt), verify with `sha256sum -c SHA256SUMS.txt`).

| File | Size | Format / Role | SHA-256 (prefix) |
| --- | ---: | --- | --- |
| `model.safetensors` | 17.41 GB | NVFP4 (`E2M1` + `E4M3` micro-scales, Vok) from [`nvidia/Qwen3.8-27B-NVFP4`](https://huggingface.co/nvidia/Qwen3.8-27B-NVFP4) | `bc8a1e00ef34e2bd` |
| `drafter/model.safetensors` | 1.21 GB | Bundled DFlash-2 block drafter from [`incoai/Qwen3.8-27B-DFlash2`](https://huggingface.co/incoai/Qwen3.8-27B-DFlash2) (Q4) | `2a1f8dae215208ce` |
| `visual.safetensors` | 921.5 MB | Native Qwen3.8 vision encoder | `1372e7ae091e73be` |
| `tokenizer.json` + configs | 9.16 MB | Upstream tokenizer, Jinja chat template, generation config | see `SHA256SUMS.txt` |
| `LICENSE` | 11.5 KB | Upstream Apache-2.0 license from `Qwen/Qwen3.8-27B` | `bbedc3fda3305820` |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by Alibaba Cloud, Qwen, NVIDIA, or IncoAI. Weights, drafter, and Vok runtime are Apache-2.0 ([`LICENSE`](LICENSE)). Changelog: [vok.sh/changelog](https://vok.sh/changelog) · Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Qwen3.8-27B-Vok-NV4/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{qwen3.8-27b-vok-nv4,
  title        = {Qwen3.8-27B-Vok-NV4: End-to-End NVFP4 Weights, NVFP4 KV Attention, and DFlash-2 Drafter},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Qwen3.8-27B-Vok-NV4}},
  note         = {Converted from nvidia/Qwen3.8-27B-NVFP4 (Qwen/Qwen3.8-27B) with incoai/Qwen3.8-27B-DFlash2 (Apache-2.0)}
}
```
