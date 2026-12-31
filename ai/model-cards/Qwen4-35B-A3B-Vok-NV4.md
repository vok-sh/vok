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

<!-- vokbench -->
**Run it:** `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4` · **[Will it run on my GPU? Very likely.](#supported-hardware--os)**

**[Speed on your GPU: VokBench](https://bench.vok.sh/models/qwen4-35b-a3b)**: RTX 5090 [557.5](https://bench.vok.sh/runs/lab-q4-5090-20261229-vok-solo-prose) tokens per second for one chat (Vok 0.6.6, 2026-12-29)

<!-- /vokbench -->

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
| **8 GB Laptop (RTX 4060M)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 2 --context 8192 --kv 4 --rows 512` | Most experts stay in RAM: keep about 28 GB of RAM free |
| **AMD Strix Halo (ROCm UMA)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 8 --context 8192 --kv 8` | Shared memory, ROCm |
| **Apple Silicon (48 GB, for example M4 Pro)** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 4 --kv 8` | Shared memory, Metal |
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
| GPU | One chat, prose | One chat, code | Measured |
| --- | ---: | ---: | --- |
| RTX 5090 | [557.5](https://bench.vok.sh/runs/lab-q4-5090-20261229-vok-solo-prose) | [894.9](https://bench.vok.sh/runs/lab-q4-5090-20261229-vok-solo-code) | Vok 0.6.6, 2026-12-29 |

Tokens per second for one request: the newest [VokBench](https://bench.vok.sh/models/qwen4-35b-a3b) run of each GPU on 2026-12-31. Each number opens its run, with the command, the version and the machine.

Also on VokBench, with the earlier package: [RTX 4090](https://bench.vok.sh/runs/seed-gi-q4-4090-c20a-solo-prose), [RTX 5080](https://bench.vok.sh/runs/run-01a272a381ba98e04756), [AMD Strix Halo (Radeon 8060S)](https://bench.vok.sh/runs/run-01a2868e19e3c2aef7f3), [RX 9070 XT](https://bench.vok.sh/runs/run-01a2687acb8f621751c3), [RX 6800](https://bench.vok.sh/runs/run-01a2623314586b509479), [RTX 4060 Laptop](https://bench.vok.sh/runs/run-01a2859b7d3f63750cdc), [GTX 1080 Ti](https://bench.vok.sh/runs/run-01a26230c7cb5eba459e). These runs show that the GPU works; they are not today's speed.

Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

[![Vok speed on each GPU, from verified VokBench runs](https://vok.sh/vokbench/qwen4-35b-a3b.svg)](https://bench.vok.sh/models/qwen4-35b-a3b)

VokBench also compares Vok with other engines on the same machine, with the command of each run.

## Precision, Quality & Limitations

- **Quantization & KV cache:** `fp4` packs NVFP4-style `E2M1` + `E4M3` block scales for the routed experts, FP8 for the other linears and the head, Q8 router/indexer, BF16/FP32 norms/embeddings, and Q4_0 hashed n-grams (`11.52 GB` in host RAM vs `41 GB` BF16). Supports `--kv 16|8|4|2|nv4` (`--kv nv4` requires native FP4 Tensor Cores on Blackwell `sm_120`/`sm_121`; other GPUs decode `fp4` weights in-kernel and use `--kv 4`, `--kv 8`, or `--kv 16`). On RTX 4090 with the earlier `fp4` weights, `--kv 2` measures perplexity `5.942` vs `5.733` at `--kv 16`. Pass `--exact` for FP32 accumulation. An independent BF16-vs-FP4 MMLU/PPL suite is not yet published.
- **Cross-script leakage guard (`--script-guard`, on by default):** Measured on AMD Radeon 8060S (`gfx1151`, `fp4`, default sampling, internal cross-script eval suite, 2026-12-13): cross-script Chinese slips dropped **`6/11 → 0/11`** across Korean, Japanese, Russian, and Hungarian at the same speed, with **`4/4`** intentional-script checks preserved (thinking, kanji, parenthetical hanja, code, explicit translations). Language is inferred from the last user message (does not detect same-script slips; disable with `--script-guard off`).
- **Drafting & media limits:** Logit-shaping options (`response_format`, penalties, `logit_bias`, `logprobs`) disable speculative drafting. Rare greedy tie-breaks can differ across batch widths due to floating-point reduction order. Video inputs require `ffmpeg` on `PATH` and `data:...;base64` URLs (`2 fps`, max `32` frames). `POST /v1/sleep` is Linux NVIDIA CUDA only.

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
