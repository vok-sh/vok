---
language:
- en
- zh
- ko
- ja
- multilingual
license: mit
license_link: LICENSE
base_model: ornith-ai/Ornith-1.5-9B
base_model_relation: quantized
pipeline_tag: image-text-to-text
tags:
- vok
- ornith
- qwen3_5
- coding-agent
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

# Ornith-1.5-9B-Vok-Q4

A 9B model for coding agents that also reads pictures, for [Vok](https://github.com/vok-sh/vok), a local AI engine. In 4 bits (`7.43 GB`) it fits an 8 GB GPU. Converted from [`ornith-ai/Ornith-1.5-9B`](https://huggingface.co/ornith-ai/Ornith-1.5-9B).

<!-- vokbench -->
**Run it:** `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4` · **Needs:** an 8 GB GPU · [Will it run on my GPU?](#supported-hardware--os)

**[Speed on your GPU: VokBench](https://bench.vok.sh/models/ornith-1.5-9b)**: RTX 4090 [175](https://bench.vok.sh/runs/run-01a2caa69996cd494cd6) (161 to 176 in three rounds) tokens per second for one chat (Vok 0.6.7 pre-release, 2026-12-31)

<!-- /vokbench -->

> **Format & Compatibility:** Branches [`cb4`](https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4/tree/cb4) (`main`, identical weights). Run with `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **7.43 GB** (`6.92 GiB`) — `6.51 GB` model + `912.1 MB` on-demand vision tower + `9.11 MB` tokenizer/configs |
| **VRAM / System RAM** | **8 GB VRAM minimum** (verified on 8 GB RTX 4060 Laptop with `0.8 GB` compositor overhead and `1.47 GB` free) |
| **Quantization** | 4-bit codebook (`cb4`) linears, 6-bit LM head, native MTP head |
| **Drafter** (guesses tokens ahead, the model checks them) | Built-in native MTP head (enabled by default; disable with `--drafts 0`) |
| **Modality** | Vision + text (`visual.safetensors` loaded on demand; pass `--no-vision` for text-only) |
| **Minimum runtime** | **`vok >= 0.4.6`** (Apache-2.0) |
| **License** | Weights: **MIT** ([`LICENSE`](LICENSE)) · Runtime (`vok` + `@vok/llm`): **Apache-2.0** |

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
| **8 GB NVIDIA (RTX 4060 / 3060 Ti / 4070M)** | `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4 --port 8000 --slots 4 --context 65536 --kv 4 --rows 512` | Fits `~118K` 4-bit KV with `~1.4 GB` VRAM free for OS |
| **12–24 GB+ NVIDIA** | `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4 --port 8000 --slots 16 --context 131072 --kv 8` | Higher concurrency & 8-bit KV |
| **AMD ROCm / HIP (Strix Halo)** | `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4 --port 8000 --slots 4 --context 32768 --kv 4` | Shared memory, ROCm |

Pre-download without serving via `vok pull vok-sh/Ornith-1.5-9B-Vok-Q4`. Interactive CLI chat: `vok chat vok-sh/Ornith-1.5-9B-Vok-Q4`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Ornith-1.5-9B-Vok-Q4","messages":[{"role":"user","content":"Write a lock-free ring buffer in C with memory_order annotations."}],"max_tokens":512,"temperature":0}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`; configure Claude Code via `vok connect claude --url http://127.0.0.1:8000 --write --verify`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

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
| RTX 4090 | [175](https://bench.vok.sh/runs/run-01a2caa69996cd494cd6) (161 to 176 in three rounds) | [190](https://bench.vok.sh/runs/run-01a2caa699986ff9a5e9) (184 to 206 in three rounds) | Vok 0.6.7 pre-release, 2026-12-31 |

Tokens per second for one request: the newest [VokBench](https://bench.vok.sh/models/ornith-1.5-9b) run of each GPU on 2026-12-31. Each number opens its run. Where a range follows, the number is the middle of three rounds and its link opens one of them.

Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

On an RTX 4090, the drafter helps one user a little with code (190 against [171](https://bench.vok.sh/runs/run-01a2ca9b73fc3970494a) tokens per second), hardly with prose, and it costs speed with many (32 users: [2,072](https://bench.vok.sh/runs/run-01a2caa699a77ed670ae) against [2,870](https://bench.vok.sh/runs/run-01a2ca9b741861b76b0b) in total), so add `--drafts 0` for many users. In ordinary chat it is slower for one user too (135 against 169, middle of three rounds), so `--drafts 0` is better there. All with `--slots 32 --context 32768 --kv 8`, Vok 0.6.7 pre-release.

We measured these before VokBench, at one request, `temperature=0`:

| GPU | Setup | Tokens per second |
| --- | --- | ---: |
| RTX 4060 Laptop (8 GB) | `--slots 4 --kv 4`, mixed prompts, MTP | 122 |
| RTX 4060 Laptop (8 GB) | `--slots 4 --kv 4 --drafts 0` | 51 |
| AMD Strix Halo (Radeon 8060S) | `--slots 4 --kv 4` | 48 |

## Precision, Quality & Limitations

- **Quantization fidelity status:** Upstream BF16 [`ornith-ai/Ornith-1.5-9B`](https://huggingface.co/ornith-ai/Ornith-1.5-9B) reports `70.6%` SWE-bench Verified and `47.0%` Terminal-Bench 2.1. Those upstream BF16 figures have **not** been re-evaluated on this 4-bit codebook (`cb4`) / 6-bit LM head conversion, and no formal BF16-vs-CB4 perplexity or KL table is published yet. Pass `--exact` whenever FP32 accumulation is needed.
- **Native MTP default:** Because built-in MTP outperformed an external DFlash drafter with one request and with four with zero extra drafter VRAM, native MTP is enabled by default.
- **8 GB VRAM headroom:** Use `--kv 4 --rows 512` for `65K` multi-agent runs when sharing an 8 GB GPU with a desktop compositor (`~1.4 GB` free headroom).

## Files, Provenance & Verification

Total footprint: **7.43 GB** (`7,431,330,946` bytes; full digests in [`SHA256SUMS.txt`](SHA256SUMS.txt), verify with `sha256sum -c SHA256SUMS.txt`).

| File | Size | Format / Role | SHA-256 (prefix) |
| --- | ---: | --- | --- |
| `model.safetensors` | 6.51 GB | 4-bit codebook (`cb4`) + 6-bit head + MTP from [`ornith-ai/Ornith-1.5-9B`](https://huggingface.co/ornith-ai/Ornith-1.5-9B) | `73166d4d3c1cf4e0` |
| `visual.safetensors` | 912.1 MB | Native vision encoder (loaded on demand) | `292376abb7e1f6cb` |
| `tokenizer.json` + configs | 9.11 MB | Upstream tokenizer, Jinja chat template, generation config | see `SHA256SUMS.txt` |
| `LICENSE` | 1.1 KB | Upstream MIT License from `ornith-ai/Ornith-1.5-9B` | `dd679eda58300347` |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by Ornith AI. Weights retain the upstream [MIT License](LICENSE); the Vok toolchain and `@vok/llm` are Apache-2.0. Changelog: [vok.sh/changelog](https://vok.sh/changelog) · Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{ornith-1.5-9b-vok-q4,
  title        = {Ornith-1.5-9B-Vok-Q4: 4-Bit Codebook Weights for 8 GB Consumer GPUs},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4}},
  note         = {Quantized from ornith-ai/Ornith-1.5-9B (MIT)}
}
```
