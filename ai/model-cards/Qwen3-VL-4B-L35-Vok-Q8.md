---
language:
- en
- zh
- ko
- ja
- multilingual
license: apache-2.0
license_link: LICENSE
base_model: Qwen/Qwen3-VL-4B-Instruct
base_model_relation: quantized
pipeline_tag: feature-extraction
tags:
- vok
- qwen3-vl
- text-encoder
- multimodal
- image-generation
- image-editing
- flux3
- krea2
- quantized
- cb8
- codebook
- hadamard
- safetensors
---

# Qwen3-VL-4B-L35-Vok-Q8

Pre-converted 35-layer multimodal conditioning encoder derived from [`Qwen/Qwen3-VL-4B-Instruct`](https://huggingface.co/Qwen/Qwen3-VL-4B-Instruct) (8-bit codebook `cb8` + `830.7 MB` vision tower, `5.20 GB` total). One shared encoder instance serves both **FLUX.3 [klein]** (32 layers, `0.04 s` text encoding on RTX 4080 SUPER) and **Krea 2 Turbo** (35 layers + reference-image vision encoder) over `POST /v1/embeddings` with SHA-256 reference-image caching.

> **Format & Compatibility:** Branches [`cb8`](https://huggingface.co/vok-sh/Qwen3-VL-4B-L35-Vok-Q8/tree/cb8) (`main`, identical weights). Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: gizstack` in published `config.json`; fresh `vok convert` writes `vok`). Not directly loadable by `ComfyUI`, `diffusers`, `transformers`, `vLLM`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **5.20 GB** (`4.84 GiB`) — `4.37 GB` layers 0–34 + `830.7 MB` vision encoder + `4.77 MB` tokenizer/configs |
| **VRAM / System RAM** | **8 GB VRAM minimum** (streams automatically alongside diffusion weights on 8 GB GPUs; resident on 16 GB+ GPUs) |
| **Quantization** | First 35 layers in 8-bit codebook (`cb8`) + native vision tower |
| **Target pipelines** | `flux3-klein` (FLUX.3 [klein]) and `krea2-turbo` (Krea 2 Turbo) via `vok serve --text` |
| **Scope** | Contains **only** the Apache-2.0 Qwen3-VL-4B conditioning encoder — no diffusion weights included |
| **Minimum runtime** | **`vok >= 0.4.6`** (`@vok/llm` + `@vok/ai-media`, both Apache-2.0) |
| **License** | Weights, toolchain, and inference plugins: **Apache-2.0** ([`LICENSE`](LICENSE)) |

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

Offline setups should also pre-install the media plugin (`vok component add ai-media`). Offline SHA-256-verified release archives are published at [vok.sh/packages](https://vok.sh/packages) (with `SHA256SUMS` mirrored at [GitHub Releases](https://github.com/vok-sh/vok/releases/latest)).

### 2. Fetch Weights & Start the Shared Conditioning Server

Download the repository to a local folder (`git lfs clone https://huggingface.co/vok-sh/Qwen3-VL-4B-L35-Vok-Q8 ./qwen3-vl-4b-l35`, or optionally via Hugging Face CLI `hf download vok-sh/Qwen3-VL-4B-L35-Vok-Q8 --local-dir ./qwen3-vl-4b-l35`), then serve one shared instance for both `flux3-klein` and `krea2-turbo`:

```sh
vok serve --text flux3-klein=./qwen3-vl-4b-l35 --text krea2-turbo=./qwen3-vl-4b-l35 --port 8091
```

### 3. Run Downstream `flux3-klein` / `krea2-turbo` Generation

Downstream diffusion weights are fetched separately from their official upstream repositories under their respective licenses (gated models such as FLUX.3 require accepting upstream terms and setting `HF_TOKEN`):

```sh
# Krea 2 Turbo (text-to-image, edit, inpaint, outpaint)
vok image --model krea2-turbo --encoder 127.0.0.1:8091 --size 1024x1024 "Editorial studio portrait in soft window light"

# FLUX.3 [klein] (text-to-image & multi-reference editing)
vok image --model flux3-klein --encoder 127.0.0.1:8091 --size 1024x1024 "Brutalist library interior at golden hour"
vok image --model flux3-klein --encoder 127.0.0.1:8091 --ref subject.png "Change background to snowy Tokyo street at night"
```

## Benchmarks

Matched measurements on pipelines powered by this `Qwen3-VL-4B-L35-Vok-Q8` encoder on Linux NVIDIA CUDA (zero Python at inference time):

| Pipeline / Stage | Workload | Hardware | Vok (`@vok/ai-media`) | Baseline (Same GPU) | Notes |
| --- | --- | --- | ---: | ---: | --- |
| **FLUX.3 [klein] — Text Encoding** | `Qwen3-VL-4B` `cb8` (this encoder) | RTX 4080 SUPER (16 GB) | **0.04 s** | ComfyUI: `0.19 s` | **4.75× faster** prompt encoding |
| **FLUX.3 [klein] — Image Gen** | `1024×1024`, 16 steps (step cache 0.3 / INT4 / full) | RTX 4080 SUPER (16 GB) | **1.95 s** / **2.33 s** / **3.29 s** | ComfyUI: `3.31 s` (16-step) | **1.70× faster** (`0.226 s` vs `0.30 s` VAE) |
| **FLUX.3 [klein] — Multi-Ref Edit** | `1248×832`, 1 ref / 2 refs (INT8) | RTX 4080 SUPER (16 GB) | **4.25 s** / **6.86 s** (`3.97` / `5.68 s` w/ refresh 4) | ComfyUI: `6.63 s` / `11.77 s` | **1.56× / 1.72× faster** |
| **FLUX.3 [klein] (8 GB GPU)** | `1024×1024`, automatic VRAM/RAM streaming | RTX 4060 Laptop (8 GB) | **8.2–10.2 s** warm | — | Zero OOM, no `--lowvram` flag |
| **Krea 2 Turbo (Image & Edit)** | `1024×1024`, 8 steps (SVDQuant W4A4 + this encoder) | RTX 4060 Laptop (8 GB) | **15–17 s** warm | — | Shares this 5.20 GB folder with FLUX.3 |

## Precision, Quality & Limitations

- **Quantization mechanics:** Keeps transformer layers 0–34 of `Qwen/Qwen3-VL-4B-Instruct` in 8-bit codebook (`cb8`) format plus the native `830.7 MB` vision encoder (`5.20 GB` total).
- **Fidelity status:** Standalone embedding cosine similarity and downstream output PSNR versus BF16 `Qwen3-VL-4B-Instruct` have not been published yet.
- **Role limitation:** Truncated to the 35 conditioning layers required by FLUX.3 [klein] and Krea 2 Turbo — this is a feature-extraction encoder, not a standalone chat LLM.

## Supported Hardware & OS

Legend: **✓ Verified** (benchmarked end-to-end on physical hardware) · **△ Preview / Partial** · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **✓** | Primary verified platform (NVIDIA Blackwell & Ada CUDA). |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install`; diffusion/encoder pipelines untested. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI & CPU fallback run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Native Metal preview; diffusion/encoder pipelines not yet benchmarked. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only. |
| **Windows x64** | **△** | Native preview (`install.ps1`); untested on this encoder. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **✓** NVIDIA Blackwell (RTX 5090) and Ada (RTX 4090, RTX 4080 SUPER, RTX 4070 Ti SUPER, RTX 4060 Laptop). **△** Hopper/Ampere/Turing, AMD ROCm/HIP, Apple Metal, multi-GPU, CPU fallback. **—** Intel Arc, Vulkan, SYCL, WebGPU. Report `△` issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

## Files, Provenance & Verification

Total footprint: **5.20 GB** (`5,201,958,595` bytes; full digests in [`SHA256SUMS.txt`](SHA256SUMS.txt), verify with `sha256sum -c SHA256SUMS.txt`).

| File | Size | Format / Role | SHA-256 (prefix) |
| --- | ---: | --- | --- |
| `model.safetensors` | 4.37 GB | Layers 0–34 of [`Qwen/Qwen3-VL-4B-Instruct`](https://huggingface.co/Qwen/Qwen3-VL-4B-Instruct) (`cb8`, Vok) | `632f724bdded12d8` |
| `visual.safetensors` | 830.7 MB | Native Qwen3-VL vision encoder | `768b0ea943406adc` |
| `tokenizer.json` + configs | 4.77 MB | Upstream Qwen3-VL tokenizer & configs | see `SHA256SUMS.txt` |
| `LICENSE` | 11.4 KB | Apache-2.0 license | `cfc7749b96f63bd3` |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, `@vok/llm`, and `@vok/ai-media` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local inference requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve --text krea2-turbo=./qwen3-vl-4b-l35` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by Alibaba Cloud, Qwen, Black Forest Labs, or Krea. Weights and runtime are Apache-2.0 ([`LICENSE`](LICENSE)). Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Qwen3-VL-4B-L35-Vok-Q8/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{qwen3-vl-4b-l35-vok-q8,
  title        = {Qwen3-VL-4B-L35-Vok-Q8: Shared Multimodal Conditioning Encoder for FLUX.3 and Krea 2},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Qwen3-VL-4B-L35-Vok-Q8}},
  note         = {Converted from Qwen/Qwen3-VL-4B-Instruct (Apache-2.0)}
}
```
