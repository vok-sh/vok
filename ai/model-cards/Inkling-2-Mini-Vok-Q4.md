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

A chat model that also reads pictures, for [Vok](https://github.com/vok-sh/vok), a local AI engine, ready to run in 4 bits (`15.54 GB`). It has 26.4 billion weights and uses 3.4 billion for each token. Converted from [`thinkingmachines/Inkling-2-Mini`](https://huggingface.co/thinkingmachines/Inkling-2-Mini), with the drafter [`incoai/Inkling-2-Mini-DFlash2`](https://huggingface.co/incoai/Inkling-2-Mini-DFlash2) for speed.

<!-- vokbench -->
**Run it:** `vok serve vok-sh/Inkling-2-Mini-Vok-Q4` · **Needs:** a 24 GB GPU (16 GB is a tight fit) · [Will it run on my GPU?](#supported-hardware--os)

**[VokBench](https://bench.vok.sh/llm)** has no run of this model yet: [be the first](https://bench.vok.sh/submit)

<!-- /vokbench -->

> **Format & Compatibility:** Branches [`cb4`](https://huggingface.co/vok-sh/Inkling-2-Mini-Vok-Q4/tree/cb4) (`main`, identical weights). Run with `vok serve vok-sh/Inkling-2-Mini-Vok-Q4`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **15.54 GB** (`14.48 GiB`) — `14.48 GB` model + `636.6 MB` ViT + `420.6 MB` DFlash-2 + `11.01 MB` tokenizer/configs |
| **VRAM / System RAM** | **24 GB VRAM recommended** (verified RTX 4090 & Strix Halo with 32 GiB or more); headless 16 GB possible with `--kv 4 --reserve 0` |
| **Quantization** | Vok 4-bit codebook (`cb4`, group size 128) |
| **Drafter** (guesses tokens ahead, the model checks them) | Bundled DFlash-2 block drafter (`--draft block`, default; use `--drafts 0` at concurrency ≥ 8) |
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
| **24 GB+ NVIDIA (RTX 4090 / 5090)** | `vok serve vok-sh/Inkling-2-Mini-Vok-Q4 --port 8000 --slots 8 --context 65536` | Bundled DFlash-2 is on |
| **AMD ROCm / HIP (Strix Halo, 32 GiB or more)** | `vok serve vok-sh/Inkling-2-Mini-Vok-Q4 --port 8000 --slots 4 --context 32768 --kv 4` | Shared memory, ROCm |
| **16 GB NVIDIA (no display on it)** | `vok serve vok-sh/Inkling-2-Mini-Vok-Q4 --port 8000 --slots 2 --context 16384 --kv 4 --reserve 0` | Tight fit; `--reserve 0` can OOM if a desktop compositor shares the GPU |

Pre-download without serving via `vok pull vok-sh/Inkling-2-Mini-Vok-Q4`. Interactive CLI chat: `vok chat vok-sh/Inkling-2-Mini-Vok-Q4`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Inkling-2-Mini-Vok-Q4","messages":[{"role":"user","content":"Solve: if 3x + 7 = 28, what is x^2 + 1?"}],"reasoning_effort":"medium","max_tokens":512,"temperature":0}'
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
No VokBench run of this model yet. Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

We measured these before VokBench, at one request, `temperature=0`, `reasoning_effort=medium`:

| GPU | Setup | Tokens per second |
| --- | --- | ---: |
| RTX 4090 (24 GB) | DFlash-2, median of 8 prompts | 174 |
| RTX 4090 (24 GB) | `--drafts 0` | 150 |
| AMD Strix Halo (Radeon 8060S) | DFlash-2, mean of 4 prompts | 47.7 |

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
