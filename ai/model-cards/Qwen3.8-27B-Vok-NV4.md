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

A 27B chat model that also reads pictures, for [Vok](https://github.com/vok-sh/vok), a local AI engine, ready to run in 4 bits. Converted from [`Qwen/Qwen3.8-27B`](https://huggingface.co/Qwen/Qwen3.8-27B) through [`nvidia/Qwen3.8-27B-NVFP4`](https://huggingface.co/nvidia/Qwen3.8-27B-NVFP4), with the drafter [`incoai/Qwen3.8-27B-DFlash2`](https://huggingface.co/incoai/Qwen3.8-27B-DFlash2) for speed.

<!-- vokbench -->
**Run it:** `vok serve vok-sh/Qwen3.8-27B-Vok-NV4` · **Needs:** a 24 GB GPU · [Will it run on my GPU?](#supported-hardware--os)

**[Speed on your GPU: VokBench](https://bench.vok.sh/models/qwen3.8-27b)**: RTX 5090 [233.7](https://bench.vok.sh/runs/run-01a2c11113081918ec7a) tokens per second for one chat (Vok 0.6.6, 2026-12-29)

<!-- /vokbench -->

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/Qwen3.8-27B-Vok-NV4/tree/fp4) (`main`, identical weights). Run with `vok serve vok-sh/Qwen3.8-27B-Vok-NV4`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **19.55 GB** (`18.21 GiB`) — `17.41 GB` model + `1.21 GB` DFlash-2 drafter + `921.5 MB` vision + `9.16 MB` tokenizer/configs |
| **VRAM / System RAM** | **24 GB VRAM minimum** (4-bit KV); a 32 GB card holds (`742,176` NVFP4 KV positions across 8 slots) |
| **Quantization** | ModelOpt-calibrated NVFP4 linears/head, Q4 DFlash-2 drafter; supports `--kv nv4|4|8|16` |
| **Drafter** (guesses tokens ahead, the model checks them) | Bundled 5-layer DFlash-2 block drafter (`--draft block`, default; disable with `--drafts 0`) |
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
| **32 GB Blackwell (RTX 5090)** | `vok serve vok-sh/Qwen3.8-27B-Vok-NV4 --port 8000 --slots 8 --context 262144 --kv nv4` | Native FP4 Tensor Cores + NVFP4 KV (`742K` positions) |
| **24 GB NVIDIA (RTX 4090)** | `vok serve vok-sh/Qwen3.8-27B-Vok-NV4 --port 8000 --slots 4 --context 32768 --kv 4` | In-kernel FP4 unpack + 4-bit KV |
| **AMD ROCm / HIP (Strix Halo, 32 GiB or more)** | `vok serve vok-sh/Qwen3.8-27B-Vok-NV4 --port 8000 --slots 4 --context 32768 --kv 4 --drafts 3` | In-kernel unpack |
| **Multi-GPU 1M context sharding** | `vok serve vok-sh/Qwen3.8-27B-Vok-NV4 --device gpu:0,1 --slots 8 --context 1048576 --kv nv4` | Pipeline sharding (`--gpus` launches replicas) |

Pre-download without serving via `vok pull vok-sh/Qwen3.8-27B-Vok-NV4`. Interactive CLI chat: `vok chat vok-sh/Qwen3.8-27B-Vok-NV4`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Qwen3.8-27B-Vok-NV4","messages":[{"role":"user","content":"Prove that the sum of the first n odd positive integers is n^2."}],"max_tokens":512,"temperature":0}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`; configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

## Supported Hardware & OS

<!-- hardware -->
**Vok very likely runs on your GPU.** This is about the engine; each model also needs enough memory.

- **Measured by us:** RTX 5090, RTX 4090, RTX PRO 6000, H100 and Strix Halo ([runs on VokBench](https://bench.vok.sh/llm)); RTX 4060 Laptop and M5 Pro (no current public run)
- **In our daily use, no public run:** RTX 3090, RTX 4070 Ti SUPER, RTX 4080
- **Reported by users:** RTX 5080, GTX 1080 Ti, RX 9070 XT and RX 6800 (on VokBench); RTX 5060 Ti, RTX 3080 Ti, RTX 3060, A10, DGX Spark and M4 Pro (elsewhere)
- **Untested, please try:** RTX 5070 and 5070 Ti, RTX 4060 and 4070, RTX 3070 and 3080, RTX 20, GTX 16, other GTX 10, A100, H200, B200, RX 9070, RX 7000 (RX 7900 XTX), other RX 6000, Instinct MI300X, all other Apple M1 to M5 (M3 Max)
- **Not yet:** Intel Arc ([follow the issue](https://github.com/vok-sh/vok/issues/14)), Windows on ARM. Alpine Linux and Intel Macs use the CPU only.

Use Linux, Windows x64 or macOS with a recent driver (AMD: ROCm on Linux, the HIP SDK on Windows). RTX 20, GTX and RX 6000 cards are slower.

**Out of memory?** Close other programs that use the GPU. Then lower `--slots`, `--context` or `--kv`, or add `--drafts 0 --no-vision`.

**It does not work?** [Open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with the output of `vok doctor` and `vok llm devices`. We want to fix it.

<!-- /hardware -->

## Benchmarks

<!-- speed -->
| GPU | One chat, prose | One chat, code | Measured |
| --- | ---: | ---: | --- |
| RTX 5090 | [233.7](https://bench.vok.sh/runs/run-01a2c11113081918ec7a) | [419.5](https://bench.vok.sh/runs/run-01a2c111130a7293e1b8) | Vok 0.6.6, 2026-12-29 |

Tokens per second for one request: the newest [VokBench](https://bench.vok.sh/models/qwen3.8-27b) run of each GPU on 2026-12-31. Each number opens its run.

Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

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

## Files, Provenance & Verification

Total footprint: **19.55 GB** (`19,553,517,231` bytes; full digests in [`SHA256SUMS.txt`](SHA256SUMS.txt), verify with `sha256sum -c SHA256SUMS.txt`).

| File | Size | Format / Role | SHA-256 (prefix) |
| --- | ---: | --- | --- |
| `model.safetensors` | 17.41 GB | NVFP4 from [`nvidia/Qwen3.8-27B-NVFP4`](https://huggingface.co/nvidia/Qwen3.8-27B-NVFP4) | `bc8a1e00ef34e2bd` |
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
