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

Pre-converted multimodal Vok 4-bit codebook package of [`ornith-ai/Ornith-1.5-9B`](https://huggingface.co/ornith-ai/Ornith-1.5-9B) (9B hybrid DeltaNet coding-agent model + 6-bit LM head + native MTP speculative head + vision tower). Fits inside an **8 GB consumer GPU** alongside `118K–122.5K` 4-bit KV cache positions with zero conversion on download.

<!-- vokbench -->
**Run it:** `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4` · **[Will it run on my GPU? Very likely.](#supported-hardware--os)**

**[VokBench](https://bench.vok.sh/llm)** has no run of this model yet: [be the first](https://bench.vok.sh/submit)

<!-- /vokbench -->

> **Format & Compatibility:** Branches [`cb4`](https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4/tree/cb4) (`main`, identical weights). Run with `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: gizstack` in published `config.json`; fresh `vok convert` writes `vok`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **7.43 GB** (`6.92 GiB`) — `6.51 GB` model + `912.1 MB` on-demand vision tower + `9.11 MB` tokenizer/configs |
| **VRAM / System RAM** | **8 GB VRAM minimum** (verified on 8 GB RTX 4060 Laptop with `0.8 GB` compositor overhead and `1.47 GB` free) |
| **Quantization** | Hadamard 4-bit codebook (`cb4`) linears, 6-bit LM head, native MTP head |
| **Speculative drafter** | Built-in native MTP head (enabled by default; disable with `--drafts 0`) |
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
No VokBench run of this model yet. Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

We measured these before VokBench, at one request, `temperature=0`:

| GPU | Setup | Tokens per second |
| --- | --- | ---: |
| RTX 4060 Laptop (8 GB) | `--slots 4 --kv 4`, mixed prompts, MTP | 122 |
| RTX 4060 Laptop (8 GB) | `--slots 4 --kv 4 --drafts 0` | 51 |
| AMD Strix Halo (Radeon 8060S) | `--slots 4 --kv 4` | 48 |

## Precision, Quality & Limitations

- **Quantization fidelity status:** Upstream BF16 [`ornith-ai/Ornith-1.5-9B`](https://huggingface.co/ornith-ai/Ornith-1.5-9B) reports `70.6%` SWE-bench Verified and `47.0%` Terminal-Bench 2.1. Those upstream BF16 figures have **not** been re-evaluated on this 4-bit Hadamard codebook (`cb4`) / 6-bit LM head conversion, and no formal BF16-vs-CB4 perplexity or KL table is published yet. Pass `--exact` whenever FP32 accumulation is needed.
- **Native MTP default:** Because built-in MTP outperformed an external DFlash drafter with one request and with four with zero extra drafter VRAM, native MTP is enabled by default.
- **8 GB VRAM headroom:** Use `--kv 4 --rows 512` for `65K` multi-agent runs when sharing an 8 GB GPU with a desktop compositor (`~1.4 GB` free headroom).

## Files, Provenance & Verification

Total footprint: **7.43 GB** (`7,431,330,946` bytes; full digests in [`SHA256SUMS.txt`](SHA256SUMS.txt), verify with `sha256sum -c SHA256SUMS.txt`).

| File | Size | Format / Role | SHA-256 (prefix) |
| --- | ---: | --- | --- |
| `model.safetensors` | 6.51 GB | Hadamard 4-bit codebook (`cb4`) + 6-bit head + MTP from [`ornith-ai/Ornith-1.5-9B`](https://huggingface.co/ornith-ai/Ornith-1.5-9B) | `73166d4d3c1cf4e0` |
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
  title        = {Ornith-1.5-9B-Vok-Q4: Hadamard 4-Bit Codebook Weights for 8 GB Consumer GPUs},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4}},
  note         = {Quantized from ornith-ai/Ornith-1.5-9B (MIT)}
}
```
