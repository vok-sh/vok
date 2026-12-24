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
- Qwen/Qwen4-35B-A3B
- RadixArk/Qwen4-35B-A3B-NVFP4
- RadixArk/Qwen4-35B-A3B-Dflash2
base_model_relation: quantized
pipeline_tag: image-text-to-text
tags:
- vok
- qwen
- qwen4
- moe
- quantized
- 4-bit
- fp4
- cb3
- fp8
- safetensors
- dflash2
- mtp
- speculative-decoding
- multimodal
- vision-language
- tool-calling
- openai-compatible
- anthropic-compatible
- mcp
---

# Qwen4-35B-A3B-Vok-NV4

Pre-converted multimodal Vok package of [`Qwen/Qwen4-35B-A3B`](https://huggingface.co/Qwen/Qwen4-35B-A3B) (35B total / 3B active MoE + native vision tower) bundled with both lossless speculative drafters — **DFlash-2** (default) and updated **Qwen4 native MTP** — plus `--script-guard` enabled by default to stop cross-script Chinese-character leakage.

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4/tree/fp4) (`main`, `35.28 GB`) · [`cb3`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4/tree/cb3) (`20.3 GB`) · [`fp8`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4/tree/fp8) (`49.79 GB`). Run with `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4[:FORMAT]`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: vok`; the `cb3` and `fp8` branches still say `gizstack`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

> **Updated 2026-12-23:** the `fp4` package now keeps attention, DeltaNet, hyper-connection and shared layers in FP8. Only the routed experts are FP4. The earlier package had all of them in FP4 and gave worse answers: on a reporter's 59 CAN coding tests it passes 31 to 35, and this one passes 57 to 59 (five runs, 292 of 295). Pull it again if you downloaded it before this date, and use `vok >= 0.4.16`, which also fixes wrong answers from the prompt cache.

## At a Glance

| Branch | Download Size | Minimum Hardware | Weight & N-Gram Precision | Command |
| --- | ---: | --- | --- | --- |
| **`fp4`** (`main`) | **35.28 GB** (`32.9 GiB`) | 8–32 GB+ VRAM, 32 GB+ RAM | FP4 (`E2M1` + `E4M3` block scales) routed experts, FP8 backbone and head, Q4_0 n-grams (`11.52 GB`) | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4` |
| **`cb3`** | **20.3 GB** (`18.9 GiB`) | 12–16 GB VRAM, 16–24 GB RAM | 3-bit codebook experts, FP4 backbone (lower answer quality, see above), FP8 head, Q2_0 n-grams (`6.4 GB`) | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4:cb3` |
| **`fp8`** | **49.79 GB** (`46.4 GiB`) | 48–96 GB VRAM (PRO 6000, H100/H200, L40S, multi-GPU) | FP8 E4M3 linears and head, Q4_0 n-grams (`11.52 GB`) | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4:fp8` |

- **Drafters:** All branches bundle `drafter/` (DFlash-2, `409 MB`, default) and `mtp/` (Qwen4 native MTP, `872 MB`, `--draft mtp`; smaller on `cb3` and `fp8`) plus `visual.safetensors` (`893 MB`, loaded on demand; skip with `--no-vision`). Only the selected drafter loads into VRAM.
- **Minimum runtime & license:** **`vok >= 0.4.16`** · Weights, toolchain, and `@vok/llm` are **Apache-2.0**.

[![1.0× real-time demo: RTX 5090, 16 GB RTX 4070 Ti SUPER, Strix Halo and an 8 GB RTX 4060 Laptop](https://img.youtube.com/vi/SxB13uQ-HUg/maxresdefault.jpg)](https://youtu.be/SxB13uQ-HUg)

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

### 2. Pick a Hardware Preset

| Hardware | Command | Notes |
| --- | --- | --- |
| **Default** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4` | Auto KV, 4 slots, port 8000 |
| **32 GB NVIDIA (RTX 5090)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 64 --kv 8` | High-concurrency VRAM-resident |
| **32 GB NVIDIA shared with other programs (about 23 GB free)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4` | No flags needed from Vok 0.6.0: the engine sizes itself to the free memory and moves some experts to RAM below about 23.4 GiB free |
| **24 GB NVIDIA (RTX 4090)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 4 --kv 8` | 100% VRAM-resident at 4 slots |
| **16 GB NVIDIA (4070 TiS / 5080)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 32 --kv 4` | Automatic VRAM/RAM tiering with 4-bit KV |
| **8 GB Laptop (RTX 4060M)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 2 --context 8192 --kv 4 --rows 512` | `19–23 tok/s` single chat (DFlash-2, 28 GB free RAM) |
| **AMD Strix Halo (ROCm UMA)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 8 --context 8192 --kv 8` | Verified on Radeon 8060S (`gfx1151`) |
| **Apple Silicon (M4 Pro 48 GB)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 4 --kv 8` | Verified via Metal |
| **Multi-GPU (2× 16 GB)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --device gpu:0,1 --slots 16 --reserve 1G` | Pipeline sharding (`--gpus` runs replicas) |

The 24, 16 and 8 GB, AMD, Apple and multi-GPU presets were measured with the earlier `fp4` package. This one needs about 0.7 GB more for its weights, so less KV or more experts in RAM on those cards.

For hosts with under 32 GB RAM, use the `:cb3` branch (`20.3 GB`) or [`vok-sh/Qwen3.5-9B-Vok-Q4`](https://huggingface.co/vok-sh/Qwen3.5-9B-Vok-Q4) (`7.43 GB`). Switch drafters via `--draft block` (default DFlash-2), `--draft mtp`, or `--drafts 0` (pure autoregressive). Interactive CLI chat: `vok chat vok-sh/Qwen4-35B-A3B-Vok-NV4`.

### 3. Send a Request & APIs

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Qwen4-35B-A3B-Vok-NV4","messages":[{"role":"user","content":"Hello"}],"max_tokens":256}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`, `/v1/models` capabilities), native Anthropic (`/v1/messages`; auto-configure Claude Code via `vok connect claude --url http://127.0.0.1:8000 --write --verify`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS). Pass `--api-key KEY` (or `VOK_AI_API_KEY`) when binding `--host 0.0.0.0`.

Custom Qwen4 safetensors or GGUF finetunes can reuse this repo's drafter:

```sh
vok convert /path/to/Qwen4-Finetune ./Qwen4-Finetune-FP4 --weights fp4 --head fp8 --ngrams 4
vok serve ./Qwen4-Finetune-FP4 --drafter vok-sh/Qwen4-35B-A3B-Vok-NV4
```

## Benchmarks

[![Vok speed on each GPU, from verified VokBench runs](https://vok.sh/vokbench/qwen4-35b-a3b.svg)](https://bench.vok.sh/models/qwen4-35b-a3b)

Click the chart for per-run commands, engine versions, machines, and cross-engine comparisons (`Basalt`, `llama.cpp`, `vLLM`, `SGLang`, `Strata`, `MLX`) on [VokBench](https://bench.vok.sh/models/qwen4-35b-a3b).

One RTX 5090, 2026-12-23, medians of five alternating runs of `vokbench --suite full --no-thinking`. Both packs come from the same `RadixArk/Qwen4-35B-A3B-NVFP4` weights with DFlash-2, 8-bit KV, 32 slots and 32K context. All answer checks passed.

| Workload | Vok 0.4.16 | Basalt main (`65d4735`) |
| --- | ---: | ---: |
| 1x Chat | 460 tok/s (25 ms) | 613 tok/s (150 ms) |
| 1x Prose | 429 tok/s (23 ms) | 617 tok/s (74 ms) |
| 1x Code | 613 tok/s (23 ms) | 885 tok/s (68 ms) |
| 1x JSON | 738 tok/s (23 ms) | 1,030 tok/s (69 ms) |
| Prefill 2K | 21,780 tok/s | 22,488 tok/s |
| Prefill 8K-26K | 23,299 tok/s | 31,153 tok/s |
| 4x | 965 tok/s (52 ms) | 1,138 tok/s (154 ms) |
| 8x | 1,396 tok/s (68 ms) | 1,545 tok/s (150 ms) |
| 16x | 1,760 tok/s (126 ms) | 2,232 tok/s (225 ms) |
| 32x | 2,689 tok/s (181 ms) | 2,908 tok/s (357 ms) |
| 32x Agents (stagger-adjusted) | 3,662 tok/s (44 ms) | 6,610 tok/s (59 ms) |

Times are the median time to the first token. Basalt is faster on throughput; Vok answers first sooner. The two results below were measured with the earlier `fp4` package.

- **77,777-token Needle-in-a-Haystack (RTX 5090 32 GB, `--slots 64 --kv 8`):** Exact retrieval in **2,553 ms** cold (**30,465 tok/s**) and **251 ms** warm (`73,728 / 77,777` tokens / `94.8%` from prefix cache); `262K` context verified on H100 NVL (94 GB).
- **CUDA VMM Sleep/Wake (RTX 5090 32 GB, Linux CUDA):** `POST /v1/sleep` drops VRAM from `29,012 MiB` to `1,010 MiB` (`28,002 MiB` released with CUDA graphs intact).

### Reproduce

```sh
vokbench run --url http://127.0.0.1:8000
```

## Precision, Quality & Limitations

- **Quantization & KV cache:** `fp4` packs NVFP4-style `E2M1` + `E4M3` block scales for the routed experts, FP8 for the other linears and the head, Q8 router/indexer, BF16/FP32 norms/embeddings, and Q4_0 hashed n-grams (`11.52 GB` in host RAM vs `41 GB` BF16). Supports `--kv 16|8|4|2|nv4` (`--kv nv4` uses native FP4 Tensor Cores on Blackwell `sm_120`/`sm_121` and unpacks in-kernel elsewhere). On RTX 4090 with the earlier `fp4` weights, `--kv 2` measures perplexity `5.942` vs `5.733` at `--kv 16`. Pass `--exact` for FP32 accumulation. An independent BF16-vs-FP4 MMLU/PPL suite is not yet published.
- **Cross-script leakage guard (`--script-guard`, on by default):** Measured on AMD Radeon 8060S (`gfx1151`, `fp4`, default sampling, internal cross-script eval suite, 2026-12-13): cross-script Chinese slips dropped **`6/11 → 0/11`** across Korean, Japanese, Russian, and Hungarian (`50.6 tok/s` off vs `51.2 tok/s` on), with **`4/4`** intentional-script checks preserved (thinking, kanji, parenthetical hanja, code, explicit translations). Language is inferred from the last user message (does not detect same-script slips; disable with `--script-guard off`).
- **Drafting & media limits:** Logit-shaping options (`response_format`, penalties, `logit_bias`, `logprobs`) disable speculative drafting. Rare greedy tie-breaks can differ across batch widths due to floating-point reduction order. Video inputs require `ffmpeg` on `PATH` and `data:...;base64` URLs (`2 fps`, max `32` frames). `POST /v1/sleep` is Linux NVIDIA CUDA only.

## Supported Hardware & OS

Legend: **✓ Verified** (tested end-to-end on physical hardware) · **△ Preview / Partial** · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **✓** | Primary verified platform (CUDA, ROCm/HIP, CPU). |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install` (`sm_121` DGX Spark support); active preview. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI & CPU inference run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Active preview broadly; **✓** verified on M4 Pro (48 GB) Metal for `Qwen4-35B-A3B`. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only (Metal targets Apple Silicon). |
| **Windows x64** | **△** | Native preview (`install.ps1`); CUDA/HIP loaders shipped. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **✓** NVIDIA Blackwell (RTX 5090; community PRO 6000 & 5060 Ti on VokBench), Ada (4090, 4070 TiS single & 2-GPU pipelined, 4060M 8 GB), Hopper (H100 NVL `262K`), AMD RDNA 3.5 (Strix Halo `gfx1151`), Apple Metal (M4 Pro 48 GB). **△** B200/A100/Ampere/Turing, discrete RDNA 3/4/2/CDNA, Windows CUDA/HIP, CPU fallback. **—** Intel Arc, Vulkan, SYCL, WebGPU. Report `△` issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

## Files, Provenance & Verification

Full per-file SHA-256 digests live in [`SHA256SUMS.txt`](SHA256SUMS.txt) on each branch (`sha256sum -c SHA256SUMS.txt`).

| File (`fp4` / `main`, `35.28 GB`) | Size | Role / Precision | Upstream Source (Apache-2.0) |
| --- | ---: | --- | --- |
| `model.safetensors` | 21.57 GB | FP4 routed experts (RadixArk's calibrated values, repacked), FP8 backbone and head, Q8 router/indexer (`cb3`: 3-bit experts; `fp8`: FP8 linears) | [`RadixArk/Qwen4-35B-A3B-NVFP4`](https://huggingface.co/RadixArk/Qwen4-35B-A3B-NVFP4) at `b5e5f10` |
| `ngrams.safetensors` | 11.52 GB | Q4_0 hashed n-grams in host RAM (`cb3`: `6.4 GB` Q2_0) | [`RadixArk/Qwen4-35B-A3B-NVFP4`](https://huggingface.co/RadixArk/Qwen4-35B-A3B-NVFP4) (its FP8 PLE) |
| `visual.safetensors` | 893 MB | Native Qwen4 vision encoder (shared across all branches) | [`Qwen/Qwen4-35B-A3B`](https://huggingface.co/Qwen/Qwen4-35B-A3B) |
| `mtp/model.safetensors` | 872 MB | Updated Qwen4 native MTP drafter (`--draft mtp`) | [`Qwen/Qwen4-35B-A3B`](https://huggingface.co/Qwen/Qwen4-35B-A3B) |
| `drafter/model.safetensors` | 409 MB | Default DFlash-2 block drafter (`--draft block`) | [`RadixArk/Qwen4-35B-A3B-Dflash2`](https://huggingface.co/RadixArk/Qwen4-35B-A3B-Dflash2) |
| `tokenizer.json` + configs | 9.1 MB | Tokenizer, chat template, [`LICENSE`](LICENSE), [`SHA256SUMS.txt`](SHA256SUMS.txt) | [`Qwen/Qwen4-35B-A3B`](https://huggingface.co/Qwen/Qwen4-35B-A3B) |

Made with `vok convert --weights fp4 --head fp8 --ngrams 4 RadixArk/Qwen4-35B-A3B-NVFP4 OUT` on `vok 0.4.16`. The sources are in the table; the changes are the repacking and quantization described above.

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok); benchmark harness at [github.com/vok-sh/vokbench](https://github.com/vok-sh/vokbench).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by Alibaba Cloud, Qwen, or RadixArk. Weights and runtime are Apache-2.0 ([`LICENSE`](LICENSE)). Changelog: [vok.sh/changelog](https://vok.sh/changelog) · Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{vok2026qwen4nv4,
  title        = {Qwen4-35B-A3B-Vok-NV4: FP4, CB3, and FP8 Vok Weights with DFlash-2 and MTP Drafters},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4}},
  note         = {Quantized from Qwen/Qwen4-35B-A3B and RadixArk/Qwen4-35B-A3B-NVFP4 (Apache-2.0) with RadixArk/Qwen4-35B-A3B-Dflash2 (Apache-2.0); benchmarks at https://bench.vok.sh/models/qwen4-35b-a3b}
}
```
