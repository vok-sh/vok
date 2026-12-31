---
language:
- en
- zh
- ko
- ja
- multilingual
license: mit
license_link: LICENSE
base_model: inclusionAI/Ming-Image-0.2-Design
base_model_relation: quantized
pipeline_tag: feature-extraction
tags:
- vok
- ming-image
- text-encoder
- multimodal
- image-generation
- image-editing
- quantized
- int4
- int8
- safetensors
---

# Ming-Image-0.2-Design-Text-Vok

Pre-converted per-layer streaming multimodal conditioning encoder for [`inclusionAI/Ming-Image-0.2-Design`](https://huggingface.co/inclusionAI/Ming-Image-0.2-Design) (quantized BailingMoE routed-expert layers + multimodal connector blocks + `1.4 GB` Qwen2.5-VL vision tower). Shrinks the `~33–39 GB` upstream BF16 encoder (`mllm/`, `connector/`, `mlp/`) by up to 3.4× so **Ming-Image 0.2 Design** runs via layer streaming even on an 8 GB consumer GPU.

<!-- vokbench -->
**[Will it run on my GPU? Very likely.](#supported-hardware--os)**

<!-- /vokbench -->

> **Format & Compatibility:** Branches [`int4`](https://huggingface.co/vok-sh/Ming-Image-0.2-Design-Text-Vok/tree/int4) (`main`, `11.58 GB`) · [`int8`](https://huggingface.co/vok-sh/Ming-Image-0.2-Design-Text-Vok/tree/int8) (`19.23 GB`). Uses Vok's pre-split per-layer streaming safetensors layout (`model-00..19.safetensors`, `connector-00..27.safetensors`). Not directly loadable by `ComfyUI`, `diffusers`, `transformers`, `vLLM`, or `llama.cpp`.

## At a Glance

| Branch | Download Size | Minimum Hardware | Quantization |
| --- | ---: | --- | --- |
| **`int4`** (`main`, default) | **11.58 GB** (`10.78 GiB`, 52 files) | **8 GB+ VRAM**, 16 GB+ RAM (page-locked layer streaming) | INT4 routed experts + connector + `1.4 GB` vision tower |
| **`int8`** | **19.23 GB** (`17.91 GiB`, 52 files) | **16–24 GB+ VRAM / host RAM** | INT8 routed experts + connector + `1.4 GB` vision tower |

- **Scope:** Contains **only** the MIT-licensed multimodal conditioning encoder — downstream diffusion weights are fetched separately when running `vok image`.
- **Minimum runtime & license:** **`vok >= 0.4.6`** (`@vok/llm` + `@vok/ai-media`, Apache-2.0) · Weights: **MIT** ([`LICENSE`](LICENSE)).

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

Download the desired branch to a local folder (`git lfs clone https://huggingface.co/vok-sh/Ming-Image-0.2-Design-Text-Vok ./ming-te-int4`, or optionally via Hugging Face CLI `hf download vok-sh/Ming-Image-0.2-Design-Text-Vok --local-dir ./ming-te-int4` / `--revision int8 --local-dir ./ming-te-int8`), then serve:

```sh
# INT4 (default main branch, 11.58 GB — streams cleanly on 8 GB+ GPUs)
vok serve --text ming-image-0.2-design=./ming-te-int4 --port 8091

# Or INT8 (int8 branch, 19.23 GB — higher precision on 16–24 GB+ hosts)
vok serve --text ming-image-0.2-design=./ming-te-int8 --port 8091
```

### 3. Generate & Edit Images

```sh
# Text-to-image poster with typography & native transparent alpha background
vok image --model ming-image-0.2-design --encoder 127.0.0.1:8091 --size 1024x1024 \
  "A clean Swiss poster with bold black text 'VOK 2026' on transparent background"

# Multi-reference image editing (up to 4 --ref images; preserves 1st reference aspect ratio)
vok image --model ming-image-0.2-design --encoder 127.0.0.1:8091 --ref product.png --ref palette.png \
  "Place the product on a minimalist stone podium matching the color palette, add label 'EDITION 01'"
```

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
VokBench measures language models, so this encoder has no page there.

<!-- /speed -->

| Metric | Hardware | Result | Notes |
| --- | --- | ---: | --- |
| **Cold encoder startup** (`int4` / `int8`) | 8 GB+ NVIDIA GPU (Linux CUDA) | **~3 s** | Pre-split page-locked layer streaming; skips 33 GB raw download & on-device conversion |
| **Multi-edit reference caching** | Same | SHA-256 cached | Vision embeddings are cached in host RAM across repeated edits |

*Measurement scope:* Per-prompt encode latency and end-to-end 12-step `1024×1024` generation timings for Ming-Image 0.2 Design are not yet tabulated on this card.

## Precision, Quality & Limitations

- **Choosing `int4` vs `int8`:** Choose `int4` (`11.58 GB`) on 8 GB VRAM / bandwidth-limited hosts and `int8` (`19.23 GB`) on 16–24 GB+ hosts when maximum routed-expert fidelity is preferred.
- **Fidelity status:** A quantitative INT4-vs-INT8 typography accuracy, embedding cosine similarity, or output PSNR comparison against the upstream BF16 encoder has not been published yet.
- **Role limitation:** Conditioning encoder for `ming-image-0.2-design` only — not a standalone chat LLM.

## Files, Provenance & Verification

Full per-file SHA-256 digests live in [`SHA256SUMS.txt`](SHA256SUMS.txt) on each branch (`int4` / `main`: **11.58 GB** across 52 files; `int8`: **19.23 GB**; verify with `sha256sum -c SHA256SUMS.txt`).

| Component | Files | Format / Role |
| --- | ---: | --- |
| `model-00.safetensors` .. `model-19.safetensors` | 20 | INT4 (`main`/`int4`) or INT8 (`int8`) routed-expert BailingMoE layers from [`inclusionAI/Ming-Image-0.2-Design`](https://huggingface.co/inclusionAI/Ming-Image-0.2-Design) |
| `connector-00.safetensors` .. `connector-27.safetensors` | 28 | Pre-converted multimodal connector blocks |
| `vision.safetensors` | 1 | `1.4 GB` Qwen2.5-VL vision encoder (`e4b97cc36cafb91b`) |
| `ends.safetensors` + `tokenizer.json` | 2 | Embeddings, final heads, and tokenizer |
| `LICENSE` | 1 | `1.1 KB` upstream MIT License (`b772c54f1f150a68`) |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, `@vok/llm`, and `@vok/ai-media` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local inference requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve --text ming-image-0.2-design=./ming-te-int4` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by inclusionAI or Ant Group. Weights retain the upstream [MIT License](LICENSE); the Vok toolchain and inference plugins are Apache-2.0. Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Ming-Image-0.2-Design-Text-Vok/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{ming-image-0.2-design-text-vok,
  title        = {Ming-Image-0.2-Design-Text-Vok: Pre-Converted Streaming Multimodal Encoder (INT4 and INT8)},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Ming-Image-0.2-Design-Text-Vok}},
  note         = {Converted from inclusionAI/Ming-Image-0.2-Design (MIT)}
}
```
