---
language:
- en
- zh
- ko
- ja
- multilingual
license: apache-2.0
license_link: LICENSE
base_model: Qwen/Qwen3-VL-32B-Instruct
base_model_relation: quantized
pipeline_tag: feature-extraction
tags:
- vok
- qwen3-vl
- text-encoder
- multimodal
- video-generation
- image-generation
- quantized
- q4_k
- safetensors
---

# Qwen3-VL-32B-L50-Vok-Q4

Pre-converted 50-layer multimodal conditioning encoder derived from [`Qwen/Qwen3-VL-32B-Instruct`](https://huggingface.co/Qwen/Qwen3-VL-32B-Instruct) (`q4_k`/`q6_k` GGUF block quantization + `356.3 MB` vision tower). Shrinks the `~66 GB` upstream BF16 checkpoint by 4.4× to `14.96 GB` so one shared encoder process can serve **MiniMax-H3** (video) and **MiniMax-H3-Image** (multi-reference editing) over `POST /v1/embeddings` with SHA-256 reference-image caching in host RAM.

<!-- vokbench -->
**[Will it run on my GPU? Very likely.](#supported-hardware--os)**

<!-- /vokbench -->

> **Format & Compatibility:** Branches [`q4_k`](https://huggingface.co/vok-sh/Qwen3-VL-32B-L50-Vok-Q4/tree/q4_k) (`main`, identical weights). Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: gizstack` in published `config.json`; fresh `vok convert` writes `vok`). Not directly loadable by `ComfyUI`, `diffusers`, `transformers`, `vLLM`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **14.96 GB** (`13.93 GiB`) — `14.60 GB` layers 0–49 + `356.3 MB` vision encoder + `7.04 MB` tokenizer/configs |
| **VRAM / System RAM** | **16 GB VRAM** recommended for resident serving; streams down to **8 GB VRAM** with host RAM (32 GB RAM recommended) |
| **Quantization** | First 50 layers in `q4_k` / `q6_k` (GGUF Q4_K/Q6_K blocks retained in Vok layout) |
| **Target pipelines** | `h3` (MiniMax-H3 video+audio) and `h3-image` (MiniMax-H3-Image multi-ref editing) via `vok serve --text` |
| **Scope** | Contains **only** the Apache-2.0 Qwen3-VL-32B conditioning encoder — no diffusion weights included |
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

Download the repository to a local folder (`git lfs clone https://huggingface.co/vok-sh/Qwen3-VL-32B-L50-Vok-Q4 ./qwen3-vl-32b-l50`, or optionally via Hugging Face CLI `hf download vok-sh/Qwen3-VL-32B-L50-Vok-Q4 --local-dir ./qwen3-vl-32b-l50`), then serve one shared instance for both `h3` and `h3-image`:

```sh
vok serve --text h3=./qwen3-vl-32b-l50 --text h3-image=./qwen3-vl-32b-l50 --port 8091
```

### 3. Run Downstream `h3` / `h3-image` Generation

Downstream diffusion model weights are fetched separately from their official upstream repositories under their respective licenses and territorial terms:

```sh
# Video generation (MiniMax-H3)
vok video --model h3 --encoder 127.0.0.1:8091 --size 832x480 "A cinematic drone shot over misty coastal cliffs at sunrise"

# Multi-reference image editing (MiniMax-H3-Image, up to 16 reference images)
vok image --model h3-image --encoder 127.0.0.1:8091 --ref subject.png "Studio portrait in warm rim lighting"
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

End-to-end pipeline runs using this `Qwen3-VL-32B-L50-Vok-Q4` encoder on Linux NVIDIA CUDA (zero Python at inference time):

| Downstream Pipeline | Workload | Hardware | Vok (`@vok/ai-media`) | Baseline (Same GPU) | Notes |
| --- | --- | --- | ---: | ---: | --- |
| **MiniMax-H3 (Video + Audio)** | `832×480`, 124 frames, 6 steps (W4A8 + Turbo LoRA) | RTX 4070 Ti SUPER (16 GB) | **31.5 s** (`4.29 s/pass`, `5.73 s` VAE) | WanGP: `85 s` (`10.8 s/pass`, `~13 s` VAE) | **2.70× faster** (`40.5 s` cold/full gate median) |
| **MiniMax-H3 (Video + Audio)** | `832×480`, 124 frames, 6 steps | RTX 4060 Laptop (8 GB) | **113.7 s** warm (`125.2 s` cold) | OOM before streaming | Automatic streaming in 8 GB VRAM |

*Measurement scope:* Standalone prompt/image encode latency and encoder-only VRAM figures are not yet broken out separately from the end-to-end MiniMax-H3 pipeline timings above.

## Precision, Quality & Limitations

- **Quantization mechanics:** Keeps transformer layers 0–49 of `Qwen/Qwen3-VL-32B-Instruct` in `q4_k`/`q6_k` blocks plus the native `356.3 MB` vision encoder, cutting disk footprint from `~66 GB` BF16 to `14.96 GB`.
- **Fidelity status:** Standalone embedding cosine similarity and downstream output PSNR versus BF16 `Qwen3-VL-32B-Instruct` have not been published yet.
- **Role limitation:** Truncated to the 50 conditioning layers required by H3 pipelines — this is a feature-extraction encoder, not a standalone chat LLM.

## Files, Provenance & Verification

Total footprint: **14.96 GB** (`14,962,978,463` bytes; full digests in [`SHA256SUMS.txt`](SHA256SUMS.txt), verify with `sha256sum -c SHA256SUMS.txt`).

| File | Size | Format / Role | SHA-256 (prefix) |
| --- | ---: | --- | --- |
| `model.safetensors` | 14.60 GB | Layers 0–49 of [`Qwen/Qwen3-VL-32B-Instruct`](https://huggingface.co/Qwen/Qwen3-VL-32B-Instruct) (`q4_k`/`q6_k`, Vok) | `9131e28d5f5d2181` |
| `visual.safetensors` | 356.3 MB | Native Qwen3-VL vision encoder | `a76f051b2aa60a03` |
| `tokenizer.json` + configs | 7.04 MB | Upstream Qwen3-VL tokenizer & config | see `SHA256SUMS.txt` |
| `LICENSE` | 11.4 KB | Apache-2.0 license | `cfc7749b96f63bd3` |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, `@vok/llm`, and `@vok/ai-media` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local inference requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve --text h3=./qwen3-vl-32b-l50` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by Alibaba Cloud, Qwen, or MiniMax. Weights and runtime are Apache-2.0 ([`LICENSE`](LICENSE)). Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Qwen3-VL-32B-L50-Vok-Q4/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{qwen3-vl-32b-l50-vok-q4,
  title        = {Qwen3-VL-32B-L50-Vok-Q4: Pre-Converted Multimodal Conditioning Encoder},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Qwen3-VL-32B-L50-Vok-Q4}},
  note         = {Converted from Qwen/Qwen3-VL-32B-Instruct (Apache-2.0)}
}
```
